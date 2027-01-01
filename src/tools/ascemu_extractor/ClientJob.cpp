/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "ClientJob.hpp"
#include "ClientDataVersion.hpp"
#include "ToolFolders.hpp"
#include "ToolProcess.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <sstream>
#include <utility>

namespace fs = std::filesystem;

namespace AscEmuExtractor
{
    namespace
    {
        // what is finished, in the output folder of the client
        constexpr char RECORD_FILE[] = "ascemu_extractor.txt";

        bool contains(std::vector<Step> const& steps, Step step)
        {
            return std::find(steps.begin(), steps.end(), step) != steps.end();
        }
    }

    char const* stepName(Step step)
    {
        switch (step)
        {
            case Step::Dbc: return "dbc";
            case Step::Maps: return "maps";
            case Step::Vmaps: return "vmaps";
            case Step::Mmaps: return "mmaps";
        }
        return "";
    }

    char const* stateName(StepState state)
    {
        switch (state)
        {
            case StepState::Missing: return "missing";
            case StepState::Unfinished: return "unfinished";
            case StepState::Outdated: return "outdated";
            case StepState::Finished: return "finished";
        }
        return "";
    }

    ClientJob::ClientJob(fs::path client, mpqlib::ClientVersion version, uint32_t build, fs::path output)
        : m_client(std::move(client)), m_source(m_client), m_version(version), m_build(build), m_output(std::move(output))
    {
        readRecords();
    }

    std::string ClientJob::description() const
    {
        return std::string(mpqlib::getClientVersionName(m_version)) + ", build " + std::to_string(m_build);
    }

    bool ClientJob::hasCurrentFiles(Step step) const
    {
        ClientData::MapCount maps;
        switch (step)
        {
            case Step::Dbc: return ClientData::readVersionFile(folder(step)) == CLIENT_DATA_VERSION;
            case Step::Maps: maps = ClientData::countMaps(folder(step), ".map", ClientData::MAP_START); break;
            case Step::Vmaps: maps = ClientData::countMaps(folder(step), ".vmtree", ClientData::VMAP_START); break;
            case Step::Mmaps: maps = ClientData::countMaps(folder(step), ".mmap", ClientData::MMAP_START); break;
        }
        return maps.total > 0 && maps.outdated == 0;
    }

    StepState ClientJob::state(Step step) const
    {
        std::error_code error;
        if (!fs::is_directory(folder(step), error) || fs::is_empty(folder(step), error))
            return StepState::Missing;

        auto const record = m_records.find(step);
        if (record != m_records.end() && (record->second.version != CLIENT_DATA_VERSION || record->second.build != m_build))
            return StepState::Outdated;

        if (!hasCurrentFiles(step))
            return record != m_records.end() && !record->second.finished ? StepState::Unfinished : StepState::Outdated;

        return record != m_records.end() && record->second.finished ? StepState::Finished : StepState::Unfinished;
    }

    std::vector<Step> ClientJob::plan(std::vector<Step> const& wanted, bool again) const
    {
        // only the mmaps are made from the files of other steps
        bool const needsMaps = contains(wanted, Step::Mmaps) && (again || state(Step::Mmaps) != StepState::Finished);

        std::vector<Step> steps;
        for (Step const step : ALL_STEPS)
        {
            bool const isWanted = contains(wanted, step);
            bool const isNeeded = needsMaps && (step == Step::Maps || step == Step::Vmaps);
            if ((isWanted && again) || ((isWanted || isNeeded) && state(step) != StepState::Finished))
                steps.push_back(step);
        }
        return steps;
    }

    bool ClientJob::run(Step step, bool again, uint32_t threads)
    {
        // The generator keeps tiles of its version. They are only right for the maps they were made from.
        if (step == Step::Mmaps)
        {
            auto const record = m_records.find(step);
            if (again || (record != m_records.end() && record->second.build != m_build))
                removeMmaps();
        }

        // written first, so a stopped step is known as unfinished the next time
        if (!ToolFolders::createFolder(m_output) || !writeRecord(step, false))
            return false;

        if (step != Step::Mmaps && !prepareSource())
            return false;

        bool success = false;
        switch (step)
        {
            case Step::Dbc: success = runDbc(); break;
            case Step::Maps: success = runMaps(); break;
            case Step::Vmaps: success = runVmaps(); break;
            case Step::Mmaps: success = runMmaps(threads); break;
        }

        if (success && !hasCurrentFiles(step))
        {
            printf("    The tool ended without an error, but the files in %s are not complete.\n", folder(step).string().c_str());
            success = false;
        }

        return success && writeRecord(step, true);
    }

    bool ClientJob::prepareSource()
    {
        if (!mpqlib::isCascClient(m_version) || mpqlib::hasBuildInfo(m_client))
            return true;

        // not in the output folder, that can be on a network share or a drive that has no links
        std::error_code error;
        fs::path const temporary = fs::temp_directory_path(error);
        if (error)
        {
            printf("    There is no folder for temporary files: %s\n", error.message().c_str());
            return false;
        }

        m_source = temporary / "ascemu_extractor" / std::to_string(std::hash<std::string>()(m_client.string()));
        return mpqlib::createClientView(m_client, m_source, m_build);
    }

    bool ClientJob::runDbc() const
    {
        // a new version file is the sign that the tables were written
        std::error_code error;
        fs::remove(folder(Step::Dbc) / ClientData::VERSION_FILE, error);

        // Cataclysm and Mists of Pandaria have their camera files beside the tables
        bool const withCameras = m_version == mpqlib::ClientVersion::Cataclysm || m_version == mpqlib::ClientVersion::MistsOfPandaria;
        std::vector<std::string> arguments = { "-i", m_source.string(), "-o", m_output.string(), "-e", withCameras ? "6" : "2" };

        if (!runTool("map_extractor", arguments, log()))
            return false;

        // the list of tables is only known for some builds of the newer clients, the others are searched
        if (mpqlib::isCascClient(m_version) && !hasCurrentFiles(Step::Dbc))
        {
            printf("    The tables of this build are not listed, the whole client is searched for them.\n");
            arguments.insert(arguments.end(), { "-s", "1" });
            return runTool("map_extractor", arguments, log());
        }

        return true;
    }

    bool ClientJob::runMaps() const
    {
        return runTool("map_extractor", { "-i", m_source.string(), "-o", m_output.string(), "-e", "1" }, log());
    }

    bool ClientJob::runVmaps() const
    {
        if (!runTool("vmap_extractor", { "-i", m_source.string(), "-o", m_output.string() }, log())
            || !runTool("vmap_assembler", { "-i", m_output.string() }, log()))
            return false;

        // only needed to make the vmaps, several gigabytes for the newer clients
        fs::path const buildings = m_output / "Buildings";
        std::error_code error;
        if (fs::exists(buildings / ClientData::VERSION_FILE, error))
            fs::remove_all(buildings, error);

        return true;
    }

    bool ClientJob::runMmaps(uint32_t threads) const
    {
        if (threads == 0)
            threads = chooseThreadCount();

        return runTool("mmaps_generator", { "-i", m_output.string(), "--threads", std::to_string(threads), "--silent" }, log());
    }

    void ClientJob::removeMmaps() const
    {
        std::vector<fs::path> files;
        std::error_code error;
        for (auto const& entry : fs::directory_iterator(folder(Step::Mmaps), error))
        {
            if (entry.path().extension() == ".mmap" || entry.path().extension() == ".mmtile")
                files.push_back(entry.path());
        }

        for (fs::path const& file : files)
            fs::remove(file, error);
    }

    void ClientJob::readRecords()
    {
        std::ifstream file(m_output / RECORD_FILE);
        std::string line;
        while (std::getline(file, line))
        {
            std::istringstream text(line);
            std::string name;
            std::string state;
            Record record;
            if (!(text >> name >> record.version >> record.build >> state))
                continue;

            record.finished = state == stateName(StepState::Finished);
            for (Step const step : ALL_STEPS)
            {
                if (name == stepName(step))
                    m_records[step] = record;
            }
        }
    }

    bool ClientJob::writeRecord(Step step, bool finished)
    {
        m_records[step] = { CLIENT_DATA_VERSION, m_build, finished };

        std::ofstream file(m_output / RECORD_FILE, std::ios::trunc);
        for (auto const& [recordStep, record] : m_records)
        {
            file << stepName(recordStep) << ' ' << record.version << ' ' << record.build << ' '
                << stateName(record.finished ? StepState::Finished : StepState::Unfinished) << '\n';
        }

        file.flush();
        if (!file)
            printf("%s can't be written\n", (m_output / RECORD_FILE).string().c_str());
        return file.good();
    }
}
