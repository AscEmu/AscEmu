/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2005-2010 MaNGOS <http://getmangos.com/>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "ParallelFor.hpp"
#include "TileAssembler.h"
#include "MapTree.h"
#include "BoundingIntervalHierarchy.h"
#include "VMapDefinitions.h"

#include <atomic>
#include <mutex>
#include <set>
#include <iomanip>
#include <sstream>
#include <filesystem>

using G3D::Vector3;
using G3D::AABox;
using G3D::inf;
using std::pair;

namespace fs = std::filesystem;

template<> struct BoundsTrait<VMAP::ModelSpawn*>
{
    static void getBounds(const VMAP::ModelSpawn* const &obj, G3D::AABox& out) { out = obj->getBounds(); }
};

namespace VMAP
{
    bool readChunk(FILE* rf, char *dest, const char *compare, uint32_t len)
    {
        if (fread(dest, sizeof(char), len, rf) != len)
        {
            return false;
        }

        return memcmp(dest, compare, len) == 0;
    }

    Vector3 ModelPosition::transform(const Vector3& pIn) const
    {
        Vector3 out = pIn * iScale;
        out = iRotation * out;
        return(out);
    }

    //=================================================================

    TileAssembler::TileAssembler(const std::string& pSrcDirName, const std::string& pDestDirName)
        : iDestDir(pDestDirName), iSrcDir(pSrcDirName), iFilterMethod(NULL), iCurrentUniqueNameId(0)
    {
        fs::create_directory(iDestDir);
    }

    TileAssembler::~TileAssembler()
    {
        //delete iCoordModelMapping;
    }

    void TileAssembler::reportProgress(const char* name, size_t done, size_t total) const
    {
        if (m_progressCallback)
            m_progressCallback(name, done, total);
    }

    bool TileAssembler::convertWorld2()
    {
        bool success = readMapSpawns();
        if (!success)
        {
            return false;
        }

        readModelGeometry();

        // export Map data
        size_t mapsDone = 0;
        for (MapData::iterator map_iter = mapData.begin(); map_iter != mapData.end() && success; ++map_iter)
        {
            // build global map tree
            std::vector<ModelSpawn*> mapSpawns;
            UniqueEntryMap::iterator entry;
            reportProgress("Joining maps", mapsDone++, mapData.size());

            std::vector<ModelSpawn*> models;
            for (auto& [id, spawn] : map_iter->second->UniqueEntries)
                if (spawn.flags & MOD_M2)
                    models.push_back(&spawn);

            // vector<bool> is not safe to be written by several threads
            std::vector<char> hasBound(models.size(), 0);
            parallelFor(models.size(), [&](size_t i) { hasBound[i] = calculateTransformedBound(*models[i]) ? 1 : 0; });

            size_t nextModel = 0;
            for (entry = map_iter->second->UniqueEntries.begin(); entry != map_iter->second->UniqueEntries.end(); ++entry)
            {
                // M2 models don't have a bound set in WDT/ADT placement data, i still think they're not used for LoS at all on retail
                if (entry->second.flags & MOD_M2)
                {
                    if (!hasBound[nextModel++])
                    {
                        break;
                    }
                }
                else if (entry->second.flags & MOD_WORLDSPAWN) // WMO maps and terrain maps use different origin, so we need to adapt :/
                {
                    /// @todo remove extractor hack and uncomment below line:
                    //entry->second.iPos += Vector3(533.33333f*32, 533.33333f*32, 0.f);
                    entry->second.iBound = entry->second.iBound + Vector3(533.33333f*32, 533.33333f*32, 0.f);
                }
                mapSpawns.push_back(&(entry->second));
                spawnedModelFiles.insert(entry->second.name);
            }

            BIH pTree;

            try
            {
                pTree.build(mapSpawns, BoundsTrait<ModelSpawn*>::getBounds);
            }
            catch (std::exception& e)
            {
                printf("Exception ""%s"" when calling pTree.build", e.what());
                return false;
            }

            // ===> possibly move this code to StaticMapTree class
            std::map<uint32_t, uint32_t> modelNodeIdx;
            for (uint32_t i = 0; i < mapSpawns.size(); ++i)
            {
                modelNodeIdx.insert(pair<uint32_t, uint32_t>(mapSpawns[i]->ID, i));
            }

            // write map tree file
            std::stringstream mapfilename;
            mapfilename << iDestDir << '/' << std::setfill('0') << std::setw(4) << map_iter->first << ".vmtree";
            FILE* mapfile = fopen(mapfilename.str().c_str(), "wb");
            if (!mapfile)
            {
                success = false;
                printf("Cannot open %s\n", mapfilename.str().c_str());
                break;
            }

            //general info
            if (success && fwrite(VMAP_MAGIC, 1, 8, mapfile) != 8)
            {
                success = false;
            }

            uint32_t globalTileID = StaticMapTree::packTileID(65, 65);
            pair<TileMap::iterator, TileMap::iterator> globalRange = map_iter->second->TileEntries.equal_range(globalTileID);
            char isTiled = globalRange.first == globalRange.second; // only maps without terrain (tiles) have global WMO
            if (success && fwrite(&isTiled, sizeof(char), 1, mapfile) != 1)
            {
                success = false;
            }

            // Nodes
            if (success && fwrite("NODE", 4, 1, mapfile) != 1)
            {
                success = false;
            }

            if (success)
            {
                success = pTree.writeToFile(mapfile);
            }

            // global map spawns (WDT), if any (most instances)
            if (success && fwrite("GOBJ", 4, 1, mapfile) != 1)
            {
                success = false;
            }

            for (TileMap::iterator glob=globalRange.first; glob != globalRange.second && success; ++glob)
            {
                success = ModelSpawn::writeToFile(mapfile, map_iter->second->UniqueEntries[glob->second]);
            }

            fclose(mapfile);

            // <====

            // write map tile files, similar to ADT files, only with extra BSP tree node info
            TileMap &tileEntries = map_iter->second->TileEntries;
            std::vector<TileMap::iterator> tiles;
            for (TileMap::iterator tile = tileEntries.begin(); tile != tileEntries.end(); tile = tileEntries.upper_bound(tile->first))
                if (tile->first != globalTileID)    // the WDT spawn has no file of its own
                    tiles.push_back(tile);

            std::atomic<bool> areTilesWritten{ true };
            uint32_t const mapId = map_iter->first;
            UniqueEntryMap const& uniqueEntries = map_iter->second->UniqueEntries;
            parallelFor(tiles.size(), [&](size_t index)
            {
                TileMap::iterator tile = tiles[index];
                uint32_t const nSpawns = static_cast<uint32_t>(tileEntries.count(tile->first));

                std::stringstream tilefilename;
                tilefilename.fill('0');
                tilefilename << iDestDir << '/' << std::setw(4) << mapId << '_';
                uint32_t x, y;
                StaticMapTree::unpackTileID(tile->first, x, y);
                tilefilename << std::setw(2) << x << '_' << std::setw(2) << y << ".vmtile";

                FILE* tilefile = fopen(tilefilename.str().c_str(), "wb");
                if (!tilefile)
                {
                    printf("Cannot open %s\n", tilefilename.str().c_str());
                    areTilesWritten = false;
                    return;
                }

                // file header and number of spawns
                bool isWritten = fwrite(VMAP_MAGIC, 1, 8, tilefile) == 8 && fwrite(&nSpawns, sizeof(uint32_t), 1, tilefile) == 1;

                for (uint32_t s = 0; s < nSpawns && isWritten; ++s, ++tile)
                {
                    ModelSpawn const& spawn = uniqueEntries.at(tile->second);
                    // MapTree nodes to update when loading tile:
                    auto const node = modelNodeIdx.find(spawn.ID);
                    isWritten = node != modelNodeIdx.end() && ModelSpawn::writeToFile(tilefile, spawn)
                        && fwrite(&node->second, sizeof(uint32_t), 1, tilefile) == 1;
                }

                if (fclose(tilefile) != 0 || !isWritten)
                    areTilesWritten = false;
            });
            success = success && areTilesWritten;
            // break; //test, extract only first map; TODO: remvoe this line
        }

        reportProgress("Joining maps", mapsDone, mapData.size());

        // add an object models, listed in temp_gameobject_models file
        exportGameobjectModels();
        // export objects
        std::vector<std::string> const modelFiles(spawnedModelFiles.begin(), spawnedModelFiles.end());
        size_t modelsDone = 0;
        std::mutex progressMutex;
        std::atomic<bool> areModelsWritten{ true };
        parallelFor(modelFiles.size(), [&](size_t index)
        {
            if (!areModelsWritten)
                return;

            if (!convertRawFile(modelFiles[index]))
            {
                printf("error converting %s\n", modelFiles[index].c_str());
                areModelsWritten = false;
                return;
            }

            std::lock_guard<std::mutex> const lock(progressMutex);
            reportProgress("Joining models", ++modelsDone, modelFiles.size());
        });
        success = success && areModelsWritten;

        //cleanup:
        mapData.clear();

        return success;
    }

    bool TileAssembler::readMapSpawns()
    {
        std::string fname = iSrcDir + "/dir_bin";
        FILE* dirf = fopen(fname.c_str(), "rb");
        if (!dirf)
        {
            printf("Could not read dir_bin file!\n");
            return false;
        }
        uint32_t mapID, tileX, tileY = 0;
        size_t check;
        G3D::Vector3 v1, v2;
        ModelSpawn spawn;
        while (!feof(dirf))
        {
            check = 0;
            // read mapID, tileX, tileY, Flags, adtID, ID, Pos, Rot, Scale, Bound_lo, Bound_hi, name
            check += fread(&mapID, sizeof(uint32_t), 1, dirf);
            if (check == 0) // EoF...
            {
                break;
            }

            check += fread(&tileX, sizeof(uint32_t), 1, dirf);
            if (check == 0)
            {
                printf("Read tileX ends with an invalid check value of 0..\n");
            }

            check += fread(&tileY, sizeof(uint32_t), 1, dirf);
            if (check == 0)
            {
                printf("Read tileY ends with an invalid check value of 0..\n");
            }

            if (!ModelSpawn::readFromFile(dirf, spawn))
            {
                break;
            }

            MapSpawns *current;
            MapData::iterator map_iter = mapData.find(mapID);
            if (map_iter == mapData.end())
            {
                mapData[mapID] = std::make_unique<MapSpawns>();
                current = mapData[mapID].get();
            }
            else
            {
                current = (*map_iter).second.get();
            }

            current->UniqueEntries.emplace(pair<uint32_t, ModelSpawn>(spawn.ID, spawn));
            current->TileEntries.emplace(pair<uint32_t, uint32_t>(StaticMapTree::packTileID(tileX, tileY), spawn.ID));
        }
        bool success = (ferror(dirf) == 0);
        fclose(dirf);
        return success;
    }

    // A model stands on thousands of places, its file is read once for all of them.
    void TileAssembler::readModelGeometry()
    {
        for (auto const& [mapId, spawns] : mapData)
            for (auto const& [id, spawn] : spawns->UniqueEntries)
                if (spawn.flags & MOD_M2)
                    m_modelGeometry.try_emplace(spawn.name);

        std::vector<std::pair<std::string const, ModelGeometry>*> models;
        for (auto& model : m_modelGeometry)
            models.push_back(&model);

        parallelFor(models.size(), [&](size_t index)
        {
            auto& [name, geometry] = *models[index];

            WorldModel_Raw raw_model;
            geometry.isRead = raw_model.Read((iSrcDir + '/' + name).c_str());
            if (!geometry.isRead)
                return;

            if (raw_model.groupsArray.size() != 1)
                printf("Warning: '%s' does not seem to be a M2 model!\n", name.c_str());

            for (GroupModel_Raw const& group : raw_model.groupsArray)
            {
                if (group.vertexArray.empty())
                    printf("error: model '%s' has no geometry!\n", name.c_str());
                geometry.vertices.insert(geometry.vertices.end(), group.vertexArray.begin(), group.vertexArray.end());
            }
        });
    }

    bool TileAssembler::calculateTransformedBound(ModelSpawn &spawn)
    {
        auto const geometry = m_modelGeometry.find(spawn.name);
        if (geometry == m_modelGeometry.end() || !geometry->second.isRead)
            return false;

        ModelPosition modelPosition;
        modelPosition.iDir = spawn.iRot;
        modelPosition.iScale = spawn.iScale;
        modelPosition.init();

        AABox modelBound;
        bool boundEmpty = true;
        for (Vector3 const& vertex : geometry->second.vertices)
        {
            Vector3 const v = modelPosition.transform(vertex);

            if (boundEmpty)
                modelBound = AABox(v, v), boundEmpty = false;
            else
                modelBound.merge(v);
        }
        spawn.iBound = modelBound + spawn.iPos;
        spawn.flags |= MOD_HAS_BOUND;
        return true;
    }

    struct WMOLiquidHeader
    {
        int xverts, yverts, xtiles, ytiles;
        float pos_x;
        float pos_y;
        float pos_z;
        short type;
    };
    //=================================================================
    bool TileAssembler::convertRawFile(const std::string& pModelFilename)
    {
        bool success = true;
        std::string filename = iSrcDir;
        if (filename.length() > 0)
        {
            filename.push_back('/');
        }

        filename.append(pModelFilename);

        WorldModel_Raw raw_model;
        if (!raw_model.Read(filename.c_str()))
        {
            return false;
        }

        // write WorldModel
        WorldModel model;
        model.setRootWmoID(raw_model.RootWMOID);
        if (!raw_model.groupsArray.empty())
        {
            std::vector<GroupModel> groupsArray;

            size_t groups = raw_model.groupsArray.size();
            for (uint32_t g = 0; g < groups; ++g)
            {
                GroupModel_Raw& raw_group = raw_model.groupsArray[g];
                groupsArray.emplace_back(GroupModel(raw_group.mogpflags, raw_group.GroupWMOID, raw_group.bounds ));
                groupsArray.back().setMeshData(raw_group.vertexArray, raw_group.triangles);
                groupsArray.back().setLiquidData(std::move(raw_group.liquid));
            }

            model.setGroupModels(groupsArray);
        }

        success = model.writeFile(iDestDir + "/" + pModelFilename + ".vmo");
        //std::cout << "readRawFile2: '" << pModelFilename << "' tris: " << nElements << " nodes: " << nNodes << "\n";
        return success;
    }

    void TileAssembler::exportGameobjectModels()
    {
        FILE* model_list = fopen((iSrcDir + "/" + "temp_gameobject_models").c_str(), "rb");
        if (!model_list)
        {
            return;
        }

        FILE* model_list_copy = fopen((iDestDir + "/" + GAMEOBJECT_MODELS).c_str(), "wb");
        if (!model_list_copy)
        {
            fclose(model_list);
            return;
        }

        fwrite(VMAP_MAGIC, 1, 8, model_list_copy);

        struct ListedModel
        {
            uint32_t displayId = 0;
            uint8_t isWmo = 0;
            std::string name;
            AABox bounds;
            bool isRead = false;
            bool hasBounds = false;
        };

        std::vector<ListedModel> models;
        ListedModel listed;
        while (fread(&listed.displayId, sizeof(uint32_t), 1, model_list) == 1)
        {
            char buff[500];
            uint32_t name_length = 0;
            if (fread(&listed.isWmo, sizeof(uint8_t), 1, model_list) != 1
                || fread(&name_length, sizeof(uint32_t), 1, model_list) != 1
                || name_length >= sizeof(buff)
                || fread(&buff, sizeof(char), name_length, model_list) != name_length)
            {
                printf("File 'temp_gameobject_models' seems to be corrupted\n");
                break;
            }

            listed.name.assign(buff, name_length);
            models.push_back(listed);
        }

        parallelFor(models.size(), [&](size_t index)
        {
            ListedModel& model = models[index];

            WorldModel_Raw raw_model;
            model.isRead = raw_model.Read((iSrcDir + "/" + model.name).c_str());
            if (!model.isRead)
                return;

            bool boundEmpty = true;
            for (GroupModel_Raw const& group : raw_model.groupsArray)
            {
                for (Vector3 const& v : group.vertexArray)
                {
                    if (boundEmpty)
                        model.bounds = AABox(v, v), boundEmpty = false;
                    else
                        model.bounds.merge(v);
                }
            }

            if (model.bounds.isEmpty())
                printf("Model %s has empty bounding box\n", model.name.c_str());
            else if (!model.bounds.isFinite())
                printf("Model %s has invalid bounding box\n", model.name.c_str());
            else
                model.hasBounds = true;
        });

        for (ListedModel const& model : models)
        {
            if (!model.isRead)
                continue;

            spawnedModelFiles.insert(model.name);
            if (!model.hasBounds)
                continue;

            uint32_t const name_length = static_cast<uint32_t>(model.name.size());
            fwrite(&model.displayId, sizeof(uint32_t), 1, model_list_copy);
            fwrite(&model.isWmo, sizeof(uint8_t), 1, model_list_copy);
            fwrite(&name_length, sizeof(uint32_t), 1, model_list_copy);
            fwrite(model.name.data(), sizeof(char), name_length, model_list_copy);
            fwrite(&model.bounds.low(), sizeof(Vector3), 1, model_list_copy);
            fwrite(&model.bounds.high(), sizeof(Vector3), 1, model_list_copy);
        }

        fclose(model_list);
        fclose(model_list_copy);
    }
        // temporary use defines to simplify read/check code (close file and return at fail)
        #define READ_OR_RETURN(V, S) if (fread((V), (S), 1, rf) != 1) { \
                                        fclose(rf); printf("readfail, op = %i\n", readOperation); return(false); }
        #define READ_OR_RETURN_WITH_DELETE(V, S) if (fread((V), (S), 1, rf) != 1) { \
                                        fclose(rf); printf("readfail, op = %i\n", readOperation); delete[] V; return(false); };
        #define CMP_OR_RETURN(V, S)  if (strcmp((V), (S)) != 0)        { \
                                        fclose(rf); printf("cmpfail, %s!=%s\n", V, S);return(false); }

    bool GroupModel_Raw::Read(FILE* rf)
    {
        char blockId[5];
        blockId[4] = 0;
        int blocksize;
        int readOperation = 0;

        READ_OR_RETURN(&mogpflags, sizeof(uint32_t));
        READ_OR_RETURN(&GroupWMOID, sizeof(uint32_t));


        Vector3 vec1, vec2;
        READ_OR_RETURN(&vec1, sizeof(Vector3));

        READ_OR_RETURN(&vec2, sizeof(Vector3));
        bounds.set(vec1, vec2);

        READ_OR_RETURN(&liquidflags, sizeof(uint32_t));

        // will this ever be used? what is it good for anyway??
        uint32_t branches;
        READ_OR_RETURN(&blockId, 4);
        CMP_OR_RETURN(blockId, "GRP ");
        READ_OR_RETURN(&blocksize, sizeof(int));
        READ_OR_RETURN(&branches, sizeof(uint32_t));
        for (uint32_t b=0; b<branches; ++b)
        {
            uint32_t indexes;
            // indexes for each branch (not used jet)
            READ_OR_RETURN(&indexes, sizeof(uint32_t));
        }

        // ---- indexes
        READ_OR_RETURN(&blockId, 4);
        CMP_OR_RETURN(blockId, "INDX");
        READ_OR_RETURN(&blocksize, sizeof(int));
        uint32_t nindexes;
        READ_OR_RETURN(&nindexes, sizeof(uint32_t));
        if (nindexes >0)
        {
            auto indexarray = std::make_unique<uint16_t[]>(nindexes);
            READ_OR_RETURN_WITH_DELETE(indexarray.get(), nindexes * sizeof(uint16_t));
            triangles.reserve(nindexes / 3);
            for (uint32_t i = 0; i < nindexes; i += 3)
            {
                triangles.push_back(MeshTriangle(indexarray[i], indexarray[i + 1], indexarray[i + 2]));
            }
        }

        // ---- vectors
        READ_OR_RETURN(&blockId, 4);
        CMP_OR_RETURN(blockId, "VERT");
        READ_OR_RETURN(&blocksize, sizeof(int));
        uint32_t nvectors;
        READ_OR_RETURN(&nvectors, sizeof(uint32_t));

        if (nvectors >0)
        {
            auto vectorarray = std::make_unique<float[]>(nvectors * 3);
            READ_OR_RETURN_WITH_DELETE(vectorarray.get(), nvectors * sizeof(float) * 3);
            for (uint32_t i = 0; i < nvectors; ++i)
            {
                vertexArray.push_back(Vector3(vectorarray.get() + 3 * i));
            }
        }
        // ----- liquid
        liquid = 0;
        if (liquidflags& 1)
        {
            WMOLiquidHeader hlq;

            // Function fread does not terminate string blockId
            READ_OR_RETURN(&blockId, 4);

            CMP_OR_RETURN(blockId, "LIQU");

            READ_OR_RETURN(&blocksize, sizeof(int));
            READ_OR_RETURN(&hlq, sizeof(WMOLiquidHeader));
            liquid = std::make_unique<WmoLiquid>(hlq.xtiles, hlq.ytiles, Vector3(hlq.pos_x, hlq.pos_y, hlq.pos_z), hlq.type);
            uint32_t size = hlq.xverts*hlq.yverts;
            READ_OR_RETURN(liquid->GetHeightStorage(), size*sizeof(float));
            size = hlq.xtiles*hlq.ytiles;
            READ_OR_RETURN(liquid->GetFlagsStorage(), size);
        }

        return true;
    }


    GroupModel_Raw::~GroupModel_Raw() = default;

    bool WorldModel_Raw::Read(const char * path)
    {
        FILE* rf = fopen(path, "rb");
        if (!rf)
        {
            printf("ERROR: Can't open raw model file: %s\n", path);
            return false;
        }

        char ident[9];
        ident[8] = '\0';
        int readOperation = 0;

        // Function fread does not terminate string ident
        READ_OR_RETURN(&ident, 8);

        CMP_OR_RETURN(ident, RAW_VMAP_MAGIC);

        // we have to read one int. This is needed during the export and we have to skip it here
        uint32_t tempNVectors;
        READ_OR_RETURN(&tempNVectors, sizeof(tempNVectors));

        uint32_t groups;
        READ_OR_RETURN(&groups, sizeof(uint32_t));
        READ_OR_RETURN(&RootWMOID, sizeof(uint32_t));

        groupsArray.resize(groups);
        bool succeed = true;
        for (uint32_t g = 0; g < groups && succeed; ++g)
        {
            succeed = groupsArray[g].Read(rf);
        }

        if (succeed) /// rf will be freed inside Read if the function had any errors.
        {
            fclose(rf);
        }

        return succeed;
    }

    // drop of temporary use defines
    #undef READ_OR_RETURN
    #undef CMP_OR_RETURN
}
