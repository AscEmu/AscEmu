/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include <array>
#include <unordered_map>
#include <vector>

#include "Units/Unit.hpp"
#include "Units/Creatures/Summons/Summon.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Management/QuestLogEntry.hpp"
#include "Management/QuestMgr.h"
#include "Server/EventableObject.h"
#include "VMapFactory.h"
#include "VMapManager2.h"
#include "MMapFactory.h"
#include "Management/ItemInterface.h"
#include "Storage/MySQLDataStore.hpp"
#include "Map/Area/AreaStorage.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Spell/Definitions/ProcFlags.hpp"
#include "Spell/Definitions/SpellDamageType.hpp"
#include "Spell/Definitions/SpellMechanics.hpp"
#include "Spell/Definitions/SpellState.hpp"
#include <Spell/Definitions/AuraInterruptFlags.hpp>
#include "Spell/SpellTarget.h"
#include "GameObject.h"
#include "GameObjectProperties.hpp"
#include "Transporter.hpp"
#include "Data/Flags.hpp"
#include "Spell/Definitions/PowerType.hpp"
#include "Spell/SpellMgr.hpp"
#include "Units/Creatures/CreatureDefines.hpp"
#include "Units/Creatures/CreatureLevelTuning.hpp"
#include "Management/Group.h"
#include "Management/ObjectMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Server/Packets/SmsgDestoyObject.h"
#include "Server/Packets/SmsgPlaySound.h"
#include "Server/Packets/SmsgGameobjectDespawnAnim.h"
#include "Server/Packets/SmsgSpellLogMiss.h"
#include "Server/Packets/SmsgAiReaction.h"
#include "Server/Packets/SmsgCancelAutoRepeat.h"
#include "Movement/PathGenerator.h"
#include "Movement/Spline/MovementPacketBuilder.h"
#include "Server/EventMgr.h"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Spell/Spell.hpp"
#include "Spell/SpellAura.hpp"
#include "Spell/SpellInfo.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Units/Stats.h"
#include "Units/Creatures/AIInterface.h"
#include "Units/Creatures/Corpse.hpp"
#include "Units/Creatures/Vehicle.hpp"
#include "Units/Players/Player.hpp"
#include "Utilities/Narrow.hpp"
#include "Utilities/Random.hpp"
#include "Utilities/MathConstants.hpp"
#include "Server/PacketBroadcast.hpp"
#include "Server/Script/InstanceScript.hpp"
#include "Version/ObjectLayout.hpp"
#include "ObjectUpdateBfA.hpp"
#include "ObjectUpdateShadowlands.hpp"
#include "ObjectUpdateDragonflight.hpp"
#include "ObjectUpdateTheWarWithin.hpp"
#include "ObjectUpdateMidnight.hpp"

// 8.x and later send their values as update field structures, 1.60 shares the 12.x serializer
namespace ObjectUpdateUF
{
    inline uint8_t wireObjectTypeId(Object const* object, Player const* target)
    {
        switch (WoW::getComparedExpansion(WoW::getServerExpansion()))
        {
            case WoW::Expansion::_BfA:          return ObjectUpdateBfA::wireObjectTypeId(object, target);
            case WoW::Expansion::_Shadowlands:  return ObjectUpdateShadowlands::wireObjectTypeId(object, target);
            case WoW::Expansion::_Dragonflight: return ObjectUpdateDragonflight::wireObjectTypeId(object, target);
            case WoW::Expansion::_TheWarWithin: return ObjectUpdateTheWarWithin::wireObjectTypeId(object, target);
            case WoW::Expansion::_Midnight:     return ObjectUpdateMidnight::wireObjectTypeId(object, target);
            default: return 0;
        }
    }

    inline void writeCreateValues(Object* object, Player* target, ByteBuffer& data)
    {
        switch (WoW::getComparedExpansion(WoW::getServerExpansion()))
        {
            case WoW::Expansion::_BfA:          ObjectUpdateBfA::writeCreateValues(object, target, data); break;
            case WoW::Expansion::_Shadowlands:  ObjectUpdateShadowlands::writeCreateValues(object, target, data); break;
            case WoW::Expansion::_Dragonflight: ObjectUpdateDragonflight::writeCreateValues(object, target, data); break;
            case WoW::Expansion::_TheWarWithin: ObjectUpdateTheWarWithin::writeCreateValues(object, target, data); break;
            case WoW::Expansion::_Midnight:     ObjectUpdateMidnight::writeCreateValues(object, target, data); break;
            default: break;
        }
    }

    inline void writeUpdateValues(Object* object, Player* target, UpdateMask const& mask, ByteBuffer& data)
    {
        switch (WoW::getComparedExpansion(WoW::getServerExpansion()))
        {
            case WoW::Expansion::_BfA:          ObjectUpdateBfA::writeUpdateValues(object, target, mask, data); break;
            case WoW::Expansion::_Shadowlands:  ObjectUpdateShadowlands::writeUpdateValues(object, target, mask, data); break;
            case WoW::Expansion::_Dragonflight: ObjectUpdateDragonflight::writeUpdateValues(object, target, mask, data); break;
            case WoW::Expansion::_TheWarWithin: ObjectUpdateTheWarWithin::writeUpdateValues(object, target, mask, data); break;
            case WoW::Expansion::_Midnight:     ObjectUpdateMidnight::writeUpdateValues(object, target, mask, data); break;
            default: break;
        }
    }
}

using Version::CorpseField;
using Version::GameObjectField;
using Version::UnitField;

using Version::ObjectField;

using namespace AscEmu::Packets;

Object::~Object()
{
    if (!isItem())
    {
        if (!IsInWorld())
        {
            m_instanceId = INSTANCEID_NOT_IN_WORLD;

            for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
            {
                if (m_currentSpell[i] != nullptr)
                    interruptSpellWithSpellType(static_cast<CurrentSpellType>(i));
            }

            for (auto travelingSpellItr = m_travelingSpells.begin(); travelingSpellItr != m_travelingSpells.end();)
            {
                delete (*travelingSpellItr).first;
                travelingSpellItr = m_travelingSpells.erase(travelingSpellItr);
            }

            removeGarbageSpells();

            for (auto pendingSpellItr = m_pendingSpells.begin(); pendingSpellItr != m_pendingSpells.end();)
            {
                delete (*pendingSpellItr);
                pendingSpellItr = m_pendingSpells.erase(pendingSpellItr);
            }

            sEventMgr.RemoveEvents(this);
        }
    }
}

namespace
{
    // object type of area triggers in 6.x and 7.x packets
    constexpr uint8_t wireTypeIdAreaTrigger = 8;

    uint8_t wireObjectTypeId(uint8_t objectTypeId)
    {
        return objectTypeId == TYPEID_AREATRIGGER ? wireTypeIdAreaTrigger : objectTypeId;
    }

    void collectGuidIndexes(const Version::LayoutTable& table, std::vector<uint16_t>& indexes)
    {
        constexpr uint16_t guidFieldSize = 16;

        for (const Version::FieldDesc& desc : table.fields)
        {
            if (desc.offset == Version::kNoField || desc.size != guidFieldSize)
                continue;

            const uint16_t count = desc.count == 0 ? 1 : desc.count;
            for (uint16_t element = 0; element < count; ++element)
                indexes.push_back(static_cast<uint16_t>((desc.offset + element * desc.stride) / sizeof(uint32_t)));
        }
    }

    // Value indexes where a guid field starts. The object values keep the 64 bit guid of the server in the
    // first half of these 16 byte fields, packets carry the 128 bit guid of the client in all four values.
    const std::vector<uint16_t>& guidValueIndexes(uint8_t objectTypeId)
    {
        static const std::array<std::vector<uint16_t>, TYPEID_AREATRIGGER + 1> indexes = []
        {
            std::array<std::vector<uint16_t>, TYPEID_AREATRIGGER + 1> result;
            const auto& layouts = Version::layouts();

            for (uint8_t typeId = 0; typeId <= TYPEID_AREATRIGGER; ++typeId)
            {
                collectGuidIndexes(layouts.object, result[typeId]);
                switch (typeId)
                {
                    case TYPEID_CONTAINER:
                        collectGuidIndexes(layouts.container, result[typeId]);
                        [[fallthrough]];
                    case TYPEID_ITEM:
                        collectGuidIndexes(layouts.item, result[typeId]);
                        break;
                    case TYPEID_PLAYER:
                        collectGuidIndexes(layouts.player, result[typeId]);
                        [[fallthrough]];
                    case TYPEID_UNIT:
                        collectGuidIndexes(layouts.unit, result[typeId]);
                        break;
                    case TYPEID_GAMEOBJECT:
                        collectGuidIndexes(layouts.gameObject, result[typeId]);
                        break;
                    case TYPEID_DYNAMICOBJECT:
                        collectGuidIndexes(layouts.dynamicObject, result[typeId]);
                        break;
                    case TYPEID_CORPSE:
                        collectGuidIndexes(layouts.corpse, result[typeId]);
                        break;
                    case TYPEID_AREATRIGGER:
                        collectGuidIndexes(layouts.areaTrigger, result[typeId]);
                        break;
                    default:
                        break;
                }
            }

            return result;
        }();

        static const std::vector<uint16_t> none;
        return objectTypeId < indexes.size() ? indexes[objectTypeId] : none;
    }

    // Mask blocks of the dynamic values of an object type (7.3.5: 17 player, 3 unit, 5 item and container,
    // 1 gameobject field). The server keeps no dynamic values, the mask is sent empty.
    uint8_t dynamicValuesBlockCount(uint8_t objectTypeId)
    {
        switch (objectTypeId)
        {
            case TYPEID_ITEM:
            case TYPEID_CONTAINER:
            case TYPEID_UNIT:
            case TYPEID_PLAYER:
            case TYPEID_GAMEOBJECT:
                return 1;
            default:
                return 0;
        }
    }

    void writeEmptyDynamicValues(ByteBuffer& data, uint8_t objectTypeId)
    {
        const uint8_t blockCount = dynamicValuesBlockCount(objectTypeId);
        data << blockCount;
        for (uint8_t block = 0; block < blockCount; ++block)
            data << uint32_t(0);
    }

    // transport part of a movement block: transport, position on it, seat and times
    void writeTransportInfo(ByteBuffer& data, const MovementInfo& info, uint32_t realmId, uint32_t mapId)
    {
        data << info.transport_guid.toGuid128(realmId, mapId);
        data << float(info.transport_position.x);
        data << float(info.transport_position.y);
        data << float(info.transport_position.z);
        data << float(info.transport_position.o);
        data << int8_t(info.transport_seat);
        data << uint32_t(info.transport_time);
        data.writeBit(info.transport_time2 != 0);
        data.writeBit(false);                           // vehicle record
        data.flushBits();

        if (info.transport_time2 != 0)
            data << uint32_t(info.transport_time2);
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// WoWData
uint64_t Object::getGuid() const { return getField<uint64_t>(ObjectField::Guid); }

void Object::setGuid(uint64_t guid)
{
    setField<uint64_t>(ObjectField::Guid, guid);
    m_wowGuid.init(guid);
    obj_movement_info.guid = guid;
}

void Object::setGuid(uint32_t low, uint32_t high) { setGuid(static_cast<uint64_t>(high) << 32 | low); }

uint32_t Object::getGuidLow() const { return getField<uint32_t>(ObjectField::GuidLow); }
void Object::setGuidLow(uint32_t low) { setGuid(low, getField<uint32_t>(ObjectField::GuidHigh)); }

uint32_t Object::getGuidHigh() const { return getField<uint32_t>(ObjectField::GuidHigh); }
void Object::setGuidHigh(uint32_t high) { setGuid(getField<uint32_t>(ObjectField::GuidLow), high); }

void Object::setObjectType(uint8_t objectTypeId)
{
    m_objectTypeId = objectTypeId;
    m_objectType = getTypeMaskForTypeId(objectTypeId);

    if (hasField(ObjectField::FieldTypeType))
    {
        setField<uint16_t>(ObjectField::FieldTypeType, m_objectType);
    }
    else if (hasField(ObjectField::Type))
    {
        setField<uint32_t>(ObjectField::Type, m_objectType);
    }
}

uint32_t Object::getEntry() const { return getField<uint32_t>(ObjectField::Entry); }
void Object::setEntry(uint32_t entry) { setField<uint32_t>(ObjectField::Entry, entry); }

// the dynamic part of the object data field, exists since Mop
uint16_t Object::getDynamicFlags() const { return getField<uint16_t>(ObjectField::DynamicFieldDynamicFlags); }
int16_t Object::getDynamicPathProgress() const
{
    if (!isGameObject())
        return 0;

    return getField<int16_t>(ObjectField::DynamicFieldPathProgress);
}
void Object::setDynamicFlags(uint16_t dynamicFlags) { setField<uint16_t>(ObjectField::DynamicFieldDynamicFlags, dynamicFlags); }
void Object::addDynamicFlags(uint16_t dynamicFlags) { setDynamicFlags(static_cast<uint16_t>(getDynamicFlags() | dynamicFlags)); }
void Object::removeDynamicFlags(uint16_t dynamicFlags) { setDynamicFlags(static_cast<uint16_t>(getDynamicFlags() & ~dynamicFlags)); }
bool Object::hasDynamicFlags(uint16_t dynamicFlags) const { return (getDynamicFlags() & dynamicFlags) != 0; }
void Object::setDynamicPathProgress(int16_t pathProgress)
{
    if (!isGameObject())
        return;

    setField<int16_t>(ObjectField::DynamicFieldPathProgress, pathProgress);
}

uint32_t Object::getViewerDynamicFlags(Player* target)
{
    if (auto* creature = ToCreature())
    {
        uint32_t dynamicFlags = creature->getDynamicFlags() & ~(U_DYN_FLAG_TAGGED_BY_OTHER | U_DYN_FLAG_TAPPED_BY_PLAYER);
        if (target != nullptr && creature->getTaggerGuid())
        {
            const bool own = creature->isTaggedByPlayerOrItsGroup(target);
            // Without a "tapped by player" flag (7.x and later numbering) "tagged" is sent only to those who did not tag it:
            // else the tagger's own creature shows grey and as somebody else's to the tagger too.
            if (uint32_t(U_DYN_FLAG_TAPPED_BY_PLAYER) == 0)
            {
                if (!own)
                    dynamicFlags |= U_DYN_FLAG_TAGGED_BY_OTHER;
            }
            else
            {
                dynamicFlags |= U_DYN_FLAG_TAGGED_BY_OTHER;
                if (own)
                    dynamicFlags |= U_DYN_FLAG_TAPPED_BY_PLAYER;
            }
        }
        return dynamicFlags;
    }

    if (auto const* unit = ToUnit())
        return unit->getDynamicFlags();

    if (isGameObject())
    {
        auto* gameobject = static_cast<GameObject*>(this);

        uint32_t dynamicFlags = gameobject->getDynamicFlags() & ~(GO_DYN_FLAG_INTERACTABLE | GO_DYN_FLAG_SPARKLE);

        // 11.x (TWW) and 12.x (Midnight) move transport path progress to movement updates (pathProgress = 0)
        const bool sendPathProgress = !WoW::isServerExpansionAtLeast(WoW::Expansion::_TheWarWithin);
        const bool isMovingTransport = gameobject->getGoType() == GAMEOBJECT_TYPE_TRANSPORT || gameobject->getGoType() == GAMEOBJECT_TYPE_MO_TRANSPORT;
        const uint16_t pathProgress = (sendPathProgress && isMovingTransport)
                                          ? static_cast<uint16_t>(gameobject->getDynamicPathProgress())
                                          : 0;

        if (target != nullptr)
        {
            auto* gobProperties = gameobject->GetGameObjectProperties();
            bool activeObject = false;

            for (const auto& questPair : gobProperties->goMap)
            {
                if (auto const* questLog = target->getQuestLogByQuestId(questPair.first->id))
                {
                    auto const* quest = questLog->getQuestProperties();
                    if (quest->count_required_mob == 0)
                        continue;

                    for (uint8_t i = 0; i < 4; ++i)
                    {
                        if (quest->required_mob_or_go[i] == static_cast<int32_t>(gameobject->getEntry()) &&
                            questLog->getMobCountByIndex(i) < quest->required_mob_or_go_count[i])
                        {
                            activeObject = true;
                            break;
                        }
                    }
                }

                if (activeObject)
                    break;
            }

            if (!activeObject)
            {
                for (const auto& questItemData : gobProperties->itemMap)
                {
                    for (const auto& itemPair : questItemData.second)
                    {
                        if (target->getQuestLogByQuestId(questItemData.first->id) == nullptr)
                            continue;

                        if (target->getItemInterface()->GetItemCount(itemPair.first) < itemPair.second)
                        {
                            activeObject = true;
                            break;
                        }
                    }

                    if (activeObject)
                        break;
                }
            }

            if (activeObject)
                dynamicFlags |= GO_DYN_FLAG_INTERACTABLE | GO_DYN_FLAG_SPARKLE;

            if (!(dynamicFlags & GO_DYN_FLAG_INTERACTABLE) && gameobject->isQuestGiver())
            {
                auto* objectQuestGiver = dynamic_cast<GameObject_QuestGiver*>(gameobject);
                if (objectQuestGiver != nullptr && objectQuestGiver->HasQuests())
                {
                    for (const auto& questRelation : objectQuestGiver->getQuestList())
                    {
                        if (questRelation == nullptr || questRelation->qst == nullptr)
                            continue;

                        auto const* questProperties = questRelation->qst;
                        if ((questRelation->type & QUESTGIVER_QUEST_START && !target->hasQuestInQuestLog(questProperties->id)
                            && sQuestMgr.CalcQuestStatus(const_cast<GameObject*>(gameobject), target, questRelation.get()) >= QuestStatus::AvailableChat) ||
                            (questRelation->type & QUESTGIVER_QUEST_END && target->hasQuestInQuestLog(questProperties->id)))
                        {
                            dynamicFlags |= GO_DYN_FLAG_INTERACTABLE;
                            break;
                        }
                    }
                }
            }
        }

        return (dynamicFlags & 0xFFFF) | (uint32_t(pathProgress) << 16);
    }

    if (isCorpse())
    {
        auto const* corpse = static_cast<Corpse const*>(this);
        uint32_t dynamicFlags = corpse->getDynamicFlags() & ~(U_DYN_FLAG_LOOTABLE | U_DYN_FLAG_TAPPED_BY_PLAYER);
        if (!corpse->loot.isLooted())
            dynamicFlags |= U_DYN_FLAG_LOOTABLE | U_DYN_FLAG_TAPPED_BY_PLAYER;
        return dynamicFlags;
    }

    return hasField(ObjectField::DynamicField) ? getField<uint32_t>(ObjectField::DynamicField) : 0;
}

float Object::getScale() const { return getField<float>(ObjectField::ScaleX); }
void Object::setScale(float scaleX) { setField<float>(ObjectField::ScaleX, scaleX); }

//////////////////////////////////////////////////////////////////////////////////////////
// Object update
void Object::updateObject()
{
    if (IsInWorld() && !m_objectUpdated)
    {
        m_WorldMap->objectUpdated(this);
        m_objectUpdated = true;
    }
}

uint32_t Object::buildCreateUpdateBlockForPlayer(ByteBuffer* data, Player* target)
{
    if (m_wowGuid.getNewGuidLen() <= 0 || target == nullptr)
        return 0;

    uint8_t updateType = UPDATETYPE_CREATE_OBJECT;
    uint16_t updateFlags = m_updateFlag;

    if (target == this)
        updateFlags |= UPDATEFLAG_SELF;

    if ((updateFlags & UPDATEFLAG_LIVING) == 0 && !obj_movement_info.transport_guid.isEmpty())
        updateFlags |= UPDATEFLAG_HAS_POSITION;

    switch (m_objectTypeId)
    {
        case TYPEID_PLAYER:
        case TYPEID_DYNAMICOBJECT:
        case TYPEID_CORPSE:
        case TYPEID_AREATRIGGER:
        case TYPEID_SCENEOBJECT:
        case TYPEID_CONVERSATION:
            {
                updateType = UPDATETYPE_CREATE_OBJECT2;
            } break;
        case TYPEID_UNIT:
            {
                // TODO: vehicles?
                if (isPet())
                {
                    updateType = UPDATETYPE_CREATE_OBJECT2;
                }
                else if (isSummon())
                {
                    // Only player summons
                    const auto summoner = getWorldMapPlayer(static_cast<Summon*>(this)->getSummonedByGuid());
                    if (summoner != nullptr)
                        updateType = UPDATETYPE_CREATE_OBJECT2;
                }
            } break;
        case TYPEID_GAMEOBJECT:
            {
                const auto* gameObj = static_cast<GameObject*>(this);

                if (gameObj->getPlayerOwner() != nullptr)
                {
                    updateType = UPDATETYPE_CREATE_OBJECT2;
                }

                if (updateFlags & UPDATEFLAG_HAS_POSITION)
                {
                    switch (gameObj->getGoType())
                    {
                        case GAMEOBJECT_TYPE_TRAP:
                        case GAMEOBJECT_TYPE_DUEL_ARBITER:
                        case GAMEOBJECT_TYPE_FLAGSTAND:
                        case GAMEOBJECT_TYPE_FLAGDROP:
                            updateType = UPDATETYPE_CREATE_OBJECT2;
                            break;
                        case GAMEOBJECT_TYPE_TRANSPORT:
                        case GAMEOBJECT_TYPE_MO_TRANSPORT:
                            updateFlags |= UPDATEFLAG_TRANSPORT;
                            break;
                        default:
                            break;
                    }
                }
                break;
            }
        default:
            break;
    }

    if (isVehicle())
        updateFlags |= UPDATEFLAG_VEHICLE;

    if (isCreatureOrPlayer())
    {
        if (dynamic_cast<Unit*>(this)->getTargetGuid() != 0)
            updateFlags |= UPDATEFLAG_HAS_TARGET;
    }

    // build our actual update
    *data << getWireUpdateType(updateType);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_BfA))
    {
        *data << m_wowGuid.toGuid128(worldConfig.getGuidRealmId(), target->GetMapId());
        *data << ObjectUpdateUF::wireObjectTypeId(this, target);
    }
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
    {
        *data << m_wowGuid.toGuid128(worldConfig.getGuidRealmId(), target->GetMapId());
        *data << wireObjectTypeId(m_objectTypeId);
    }
    else
    {
        *data << m_wowGuid;
        *data << uint8_t(m_objectTypeId);
    }

    buildMovementUpdate(data, updateFlags, target);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_BfA))
    {
        // 8.x+: the values as update field structures
        ObjectUpdateUF::writeCreateValues(this, target, *data);
        return 1;
    }

    // Classic up to Legion: raw update field masks

    // we have dirty data, or are creating for ourselves.
    UpdateMask updateMask;
    updateMask.SetCount(m_valuesCount);
    setCreateBits(&updateMask, target);

    if ((updateType == UPDATETYPE_CREATE_OBJECT || updateType == UPDATETYPE_CREATE_OBJECT2))
    {
        for (uint32_t idx = 0; idx < m_valuesCount; ++idx)
        {
            if (updateMask.GetBit(idx) && m_uint32Values[idx] == 0)
                updateMask.UnsetBit(idx);
        }
    }

    // this will cache automatically if needed
    buildValuesUpdate(updateType, data, &updateMask, target);

    // Update count
    return 1;
}

void Object::prepareInitialCreateForPlayer(Player* /*target*/)
{
}

void Object::queueInitialVisiblePacketsForPlayer(Player* /*target*/)
{
}

void Object::forceBuildUpdateValueForField(uint32_t field, Player* target)
{
    if (target == nullptr)
        return;

    m_updateMask.SetBit(field);

    ByteBuffer buffer(500);
    BuildValuesUpdateBlockForPlayer(&buffer, target);
    target->getUpdateMgr().pushUpdateData(&buffer, 1);
}

void Object::forceBuildUpdateValueForFields(uint32_t const* fields, Player* target)
{
    if (target == nullptr)
        return;

    for (uint32_t i = 0; fields[i] != 0; ++i)
        m_updateMask.SetBit(fields[i]);

    ByteBuffer buffer(500);
    BuildValuesUpdateBlockForPlayer(&buffer, target);
    target->getUpdateMgr().pushUpdateData(&buffer, 1);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Position functions
bool Object::isInRange(LocationVector location, float square_r) const
{
    return getDistanceSq(location) <= square_r;
}

bool Object::isInRange(float x, float y, float z, float square_r) const
{
    return getDistanceSq(x, y, z) <= square_r;
}

float Object::getDistanceSq(LocationVector comp) const
{
    return comp.distanceSquare(m_position);
}

float Object::getDistanceSq(float x, float y, float z) const
{
    return m_position.distanceSquare({ x, y, z });
}

//////////////////////////////////////////////////////////////////////////////////////////
// Spell functions
Spell* Object::getCurrentSpell(CurrentSpellType spellType) const
{
    return m_currentSpell[spellType];
}

Spell* Object::getCurrentSpellById(uint32_t spellId) const
{
    for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
    {
        if (m_currentSpell[i] == nullptr)
            continue;
        if (m_currentSpell[i]->getSpellInfo()->getId() == spellId)
            return m_currentSpell[i];
    }
    return nullptr;
}

void Object::setCurrentSpell(Spell* curSpell)
{
    if (curSpell != nullptr) // curSpell cannot be nullptr
    {
        // Get current spell type
        CurrentSpellType spellType = CURRENT_GENERIC_SPELL;
        if (curSpell->getSpellInfo()->isOnNextMeleeAttack())
        {
            // Melee spell
            spellType = CURRENT_MELEE_SPELL;
        }
        else if (curSpell->getSpellInfo()->isRangedAutoRepeat())
        {
            // Autorepeat spells (Auto shot / Shoot (wand))
            spellType = CURRENT_AUTOREPEAT_SPELL;
        }
        else if (curSpell->getSpellInfo()->isChanneled())
        {
            // Channeled spells
            spellType = CURRENT_CHANNELED_SPELL;
        }

        // We've already set this spell to current spell, ignore
        if (curSpell == m_currentSpell[spellType])
            return;

        // Interrupt spell with same spell type
        interruptSpellWithSpellType(spellType);

        // Handle spelltype specific cases
        switch (spellType)
        {
        case CURRENT_GENERIC_SPELL:
        {
            // Generic spells break channeled spells
            interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);

            if (m_currentSpell[CURRENT_AUTOREPEAT_SPELL] != nullptr)
            {
                // Generic spells do not break Auto Shot
                if (m_currentSpell[CURRENT_AUTOREPEAT_SPELL]->getSpellInfo()->getId() != 75)
                    interruptSpellWithSpellType(CURRENT_AUTOREPEAT_SPELL);
            }
        } break;
        case CURRENT_CHANNELED_SPELL:
        {
            // Channeled spells break generic spells
            interruptSpellWithSpellType(CURRENT_GENERIC_SPELL);
            // as well break channeled spells too
            interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);

            // Also break autorepeat spells, unless it's Auto Shot
            if (m_currentSpell[CURRENT_AUTOREPEAT_SPELL] != nullptr && m_currentSpell[CURRENT_AUTOREPEAT_SPELL]->getSpellInfo()->getId() != 75)
                interruptSpellWithSpellType(CURRENT_AUTOREPEAT_SPELL);
        } break;
        case CURRENT_AUTOREPEAT_SPELL:
        {
            // Other autorepeats than Auto Shot break non-delayed generic and channeled spells
            if (curSpell->getSpellInfo()->getId() != 75)
            {
                interruptSpellWithSpellType(CURRENT_GENERIC_SPELL);
                interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);
            }

            if (isPlayer())
                static_cast<Player*>(this)->m_FirstCastAutoRepeat = true;
        } break;
        default:
            break;
        }

        // If spell is not yet cancelled, force it
        if (m_currentSpell[spellType] != nullptr)
            m_currentSpell[spellType]->finish(false);

        // Set new current spell
        m_currentSpell[spellType] = curSpell;
    }
    else
    {
        sLogger.failure("Object::setCurrentSpell tried to set invalid current spell (nullptr)");
    }
}

void Object::interruptSpell(uint32_t spellId, bool checkMeleeSpell)
{
    for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
    {
        if (!checkMeleeSpell && i == CURRENT_MELEE_SPELL)
            continue;

        if (m_currentSpell[i] != nullptr && (spellId == 0 || m_currentSpell[i]->getSpellInfo()->getId() == spellId))
            interruptSpellWithSpellType(CurrentSpellType(i));
    }
}

void Object::interruptSpellWithSpellType(CurrentSpellType spellType)
{
    Spell* curSpell = m_currentSpell[spellType];
    if (curSpell != nullptr)
    {
        if (spellType == CURRENT_AUTOREPEAT_SPELL)
        {
            if (isPlayer() && IsInWorld())
            {
                // Send server-side cancel message
                SmsgCancelAutoRepeat sendPacket(GetNewGUID());
                PacketBroadcast::sendToSet(*this, sendPacket);
            }
        }

        // a channeled spell replaced while applying its own effects ends without interrupt packets
        if (curSpell->isExecutingEffects() && curSpell->getState() == SPELL_STATE_CHANNELING)
            curSpell->finish(false);
        else
            curSpell->cancel();
        m_currentSpell[spellType] = nullptr;
    }
}

bool Object::isCastingSpell(bool skipChanneled /*= false*/, bool skipAutorepeat /*= false*/, bool isAutoshoot /*= false*/) const
{
    // Check generic spell, but ignore finished spells
    if (m_currentSpell[CURRENT_GENERIC_SPELL] != nullptr && m_currentSpell[CURRENT_GENERIC_SPELL]->getState() != SPELL_STATE_FINISHED && m_currentSpell[CURRENT_GENERIC_SPELL]->getCastTimeLeft() > 0 &&
        (!isAutoshoot || !(m_currentSpell[CURRENT_GENERIC_SPELL]->getSpellInfo()->getAttributesExB() & ATTRIBUTESEXB_NOT_RESET_AUTO_ATTACKS)))
    {
        return true;
    }

    // If not skipped, check channeled spell
    if (!skipChanneled && m_currentSpell[CURRENT_CHANNELED_SPELL] != nullptr && m_currentSpell[CURRENT_CHANNELED_SPELL]->getState() != SPELL_STATE_FINISHED &&
        (!isAutoshoot || !(m_currentSpell[CURRENT_CHANNELED_SPELL]->getSpellInfo()->getAttributesExB() & ATTRIBUTESEXB_NOT_RESET_AUTO_ATTACKS)))
    {
        return true;
    }

    // If not skipped, check autorepeat spell
    if (!skipAutorepeat && m_currentSpell[CURRENT_AUTOREPEAT_SPELL] != nullptr)
    {
        return true;
    }
    return false;
}

Spell* Object::findCurrentCastedSpellBySpellId(uint32_t spellId)
{
    for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
    {
        if (m_currentSpell[i] == nullptr)
            continue;
        if (m_currentSpell[i]->getSpellInfo()->getId() == spellId)
            return m_currentSpell[i];
    }
    return nullptr;
}

DamageInfo Object::doSpellDamage(Unit* victim, uint32_t spellId, float_t dmg, uint8_t effIndex, bool isTriggered/* = false*/, bool isPeriodic/* = false*/, bool isLeech/* = false*/, std::optional<float> critChance/* = std::nullopt*/, Spell* spell/* = nullptr*/, Aura* aur/* = nullptr*/, AuraEffectModifier* aurEff/* = nullptr*/)
{
    if (victim == nullptr || !victim->isAlive())
        return DamageInfo();

    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
        return DamageInfo();

    float_t damage = dmg;
    const auto school = spellInfo->getFirstSchoolFromSchoolMask();

    // Create damage info
    DamageInfo dmgInfo;
    dmgInfo.schoolMask = SchoolMask(spellInfo->getSchoolMask());
    dmgInfo.isPeriodic = isPeriodic;

    // Check if victim is immune to this school
    // or if victim has god mode cheat
    if (victim->m_schoolImmunityList[school] != 0 ||
        (victim->isPlayer() && static_cast<Player*>(victim)->m_cheats.hasGodModeCheat))
    {
        if (isCreatureOrPlayer())
            static_cast<Unit*>(this)->sendSpellOrDamageImmune(getGuid(), victim, spellId);

        return DamageInfo();
    }

    // Setup proc flags
    dmgInfo.victimProcFlags = PROC_ON_TAKEN_ANY_DAMAGE;

    if (!isPeriodic)
    {
        switch (spellInfo->getDmgClass())
        {
            case SPELL_DMG_TYPE_NONE:
                dmgInfo.attackerProcFlags |= PROC_ON_DONE_NEGATIVE_SPELL_DAMAGE_CLASS_NONE;
                dmgInfo.victimProcFlags |= PROC_ON_TAKEN_NEGATIVE_SPELL_DAMAGE_CLASS_NONE;
                break;
            case SPELL_DMG_TYPE_MAGIC:
                dmgInfo.attackerProcFlags |= PROC_ON_DONE_NEGATIVE_SPELL_DAMAGE_CLASS_MAGIC;
                dmgInfo.victimProcFlags |= PROC_ON_TAKEN_NEGATIVE_SPELL_DAMAGE_CLASS_MAGIC;
                break;
            case SPELL_DMG_TYPE_MELEE:
                dmgInfo.attackerProcFlags |= PROC_ON_DONE_MELEE_SPELL_HIT;
                dmgInfo.victimProcFlags |= PROC_ON_TAKEN_MELEE_SPELL_HIT;
                break;
            case SPELL_DMG_TYPE_RANGED:
                dmgInfo.attackerProcFlags |= PROC_ON_DONE_RANGED_SPELL_HIT;
                dmgInfo.victimProcFlags |= PROC_ON_TAKEN_RANGED_SPELL_HIT;
                break;
            default:
                break;
        }
    }
    else
    {
        dmgInfo.attackerProcFlags |= PROC_ON_DONE_PERIODIC;
        dmgInfo.victimProcFlags |= PROC_ON_TAKEN_PERIODIC;
    }

    if (isCreatureOrPlayer())
    {
        const auto casterUnit = static_cast<Unit*>(this);
        casterUnit->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_START_ATTACK);
    }

    // Mage talent - Torment the Weak
    if (isPlayer() && (victim->hasAuraWithMechanic(MECHANIC_ENSNARED) || victim->hasAuraWithMechanic(MECHANIC_DAZED)))
    {
        const auto pct = static_cast<float_t>(static_cast<Player*>(this)->m_increaseDmgSnaredSlowed);
        damage = damage * (1.0f + (pct / 100.0f));
    }

    // Check if spell can crit
    if (auto* const thisUnit = ToUnit(); thisUnit != nullptr && damage > 0.0f)
    {
        // If the crit chance is pre calculated, do not alter it pre-WoD
        // Patch 6.0.2: "Periodic damage and healing effects now dynamically recalculate
        // their damage, healing, critical chance and multipliers on every tick."
        if ((!critChance.has_value() || WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD)) &&
            !(spellInfo->getAttributesExB() & ATTRIBUTESEXB_CANT_CRIT))
        {
            if (isPeriodic)
            {
                // For periodic effects use aura's own crit chance
                if (aur != nullptr)
                    critChance = aur->getCritChance();
            }
            else if (spell != nullptr)
            {
                critChance = thisUnit->getSpellCriticalChanceDone(spellInfo, spell, nullptr);
            }

            critChance = victim->getSpellCriticalChanceTaken(spellInfo, thisUnit, critChance.value_or(0.0f));
        }

        // Mage - Shatter crit calculated at spell hit
        // Patch 7.0: "Due to the importance of Shatter, Frost Mage damage will be calculated on impact, rather than on finishing the cast"
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Legion))
        {
            if (critChance.has_value() && critChance.value_or(0.0f) > 0.0f)
            {
                if (const auto* thisPlayer = ToPlayer(); thisPlayer != nullptr && (victim->m_rootCounter - victim->m_stunned))
                    *critChance += static_cast<float_t>(thisPlayer->m_rootedCritChanceBonus);
            }
        }

        dmgInfo.isCritical = Util::checkChance(critChance.value_or(0.0f));
        dmgInfo.critChance = critChance;

        // Get critical spell damage bonus
        if (dmgInfo.isCritical)
            damage = thisUnit->getCriticalDamageBonusForSpell(damage, victim, spell, aur);
    }

    // Resilience
    ///\ todo: move this elsewhere and fix this
    float_t damageReductionPct = 1.0f;
    if (victim->isPlayer())
    {
        auto resilienceValue = static_cast<Player*>(victim)->calcRating(CR_CRIT_TAKEN_SPELL) / 100.0f;
        if (resilienceValue > 1.0f)
            resilienceValue = 1.0f;
        damageReductionPct -= resilienceValue;
    }
    damage *= damageReductionPct;

    if (damage < 0.0f)
        damage = 0.0f;

    // For periodic auras convert the float amount to integer and save the damage fraction for next tick
    if (isPeriodic && aur != nullptr && aurEff != nullptr)
    {
        damage += aurEff->getEffectDamageFraction();
        if (aur->getTimeLeft() >= aurEff->getEffectAmplitude())
        {
            dmgInfo.fullDamage = static_cast<int32_t>(damage);
            aurEff->setEffectDamageFraction(damage - dmgInfo.fullDamage);
        }
        else
        {
            // In case this is the last tick, just round the value
            dmgInfo.fullDamage = Util::float2int32(damage);
        }
    }
    else
    {
        // If this is a direct damage spell just round the value
        dmgInfo.fullDamage = Util::float2int32(damage);
    }

    dmgInfo.realDamage = dmgInfo.fullDamage;

    // a level range creature deals the damage of the victim's level
    if (auto const* scalingCaster = ToCreature(); CreatureLevelTuning::isScaling(scalingCaster))
    {
        dmgInfo.fullDamage = Util::float2int32(dmgInfo.fullDamage * CreatureLevelTuning::damageMultiplierForTarget(scalingCaster, victim));
        dmgInfo.realDamage = dmgInfo.fullDamage;
    }

    // Calculate resistance reduction
    if (dmgInfo.realDamage > 0 && isCreatureOrPlayer() && !(isPeriodic && school == SCHOOL_NORMAL))
    {
        static_cast<Unit*>(this)->calculateResistanceReduction(victim, &dmgInfo, spellInfo, 0.0f);
        if (dmgInfo.resistedDamage > static_cast<uint32_t>(dmgInfo.fullDamage))
            dmgInfo.realDamage = 0;
        else
            dmgInfo.realDamage = dmgInfo.fullDamage - dmgInfo.resistedDamage;
    }

    // Check for absorb effects
    dmgInfo.absorbedDamage = victim->absorbDamage(SchoolMask(spellInfo->getSchoolMask()), &dmgInfo.realDamage);

    // Check for damage split target
    if (victim->m_damageSplitTarget != nullptr)
        dmgInfo.realDamage = victim->doDamageSplitTarget(dmgInfo.realDamage, dmgInfo.schoolMask, false);

    // Get estimated overkill amount
    const auto overKill = victim->calculateEstimatedOverKillForCombatLog(dmgInfo.realDamage);

    // Send packet
    if (isPeriodic && aurEff != nullptr && isCreatureOrPlayer())
    {
        const auto wasPacketSent = victim->sendPeriodicAuraLog(GetNewGUID(), victim->GetNewGUID(), spellInfo, dmgInfo.realDamage, overKill, dmgInfo.absorbedDamage, dmgInfo.resistedDamage, aurEff->getAuraEffectType(), dmgInfo.isCritical);

        // In case periodic log couldn't be sent, send normal spell log
        // Required for leech and mana burn auras
        if (!wasPacketSent)
            victim->sendSpellNonMeleeDamageLog(this, victim, spellInfo, dmgInfo.realDamage, dmgInfo.absorbedDamage, dmgInfo.resistedDamage, 0, overKill, true, dmgInfo.isCritical);
    }
    else
    {
        victim->sendSpellNonMeleeDamageLog(this, victim, spellInfo, dmgInfo.realDamage, dmgInfo.absorbedDamage, dmgInfo.resistedDamage, 0, overKill, false, dmgInfo.isCritical);
    }

    // Create damaging health batch event
    auto healthBatch = std::make_unique<HealthBatchEvent>();
    healthBatch->caster = dynamic_cast<Unit*>(this); // can be nullptr
    healthBatch->damageInfo = dmgInfo;
    healthBatch->isPeriodic = isPeriodic;
    healthBatch->spellInfo = spellInfo;

    if (isLeech)
    {
        const uint8_t index = aur != nullptr && aurEff->getAuraEffectType() != SPELL_AURA_NONE ? aurEff->getEffectIndex() : effIndex;
        healthBatch->isLeech = true;
        healthBatch->leechMultipleValue = spellInfo->getEffectMultipleValue(index);
    }

    victim->addHealthBatchEvent(std::move(healthBatch));

    // Tagging should happen when damage packets are sent
    const auto plrOwner = getPlayerOwnerOrSelf();
    if (plrOwner != nullptr && victim->isCreature() && victim->isTaggableFor(ToUnit()))
    {
        victim->setTaggerGuid(ToUnit());
        plrOwner->tagUnit(victim);
    }

    if (isCreatureOrPlayer())
    {
        const auto casterUnit = dynamic_cast<Unit*>(this);
        if (casterUnit != victim)
        {
            if (spell == nullptr && !isPeriodic)
            {
                // Send initial threat
                if (victim->isCreature())
                    victim->getAIInterface()->onHostileAction(casterUnit);

                // Handle combat for both caster and target
                casterUnit->getCombatHandler().onHostileAction(victim);
                victim->getCombatHandler().takeCombatAction(casterUnit);
            }

            // Add real threat
            if (victim->getThreatManager().canHaveThreatList())
            {
                const auto threat = dmgInfo.realDamage == 0 ? 1 : dmgInfo.realDamage;
                const auto _spellInfo = spell != nullptr ? spell->getSpellInfo() : spellInfo;
                victim->getThreatManager().addThreat(casterUnit, static_cast<float>(threat), _spellInfo, false, false, spell);
            }
        }

        // Handle procs
        victim->handleProc(dmgInfo.victimProcFlags, casterUnit, spellInfo, dmgInfo, isTriggered);
        // If called from spell class, handle caster's procs when spell has finished all targets
        if (spell == nullptr)
            casterUnit->handleProc(dmgInfo.attackerProcFlags, victim, spellInfo, dmgInfo, isTriggered);
    }

    if (isPlayer())
        static_cast<Player*>(this)->m_castedAmount[school] = dmgInfo.realDamage;

    // Cause push back to victim's spell casting if damage was not fully absorbed
    if (!(dmgInfo.realDamage == 0 && dmgInfo.absorbedDamage > 0) && !isPeriodic)
    {
        if (victim->getCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr && victim->getCurrentSpell(CURRENT_CHANNELED_SPELL)->getCastTimeLeft() > 0)
            victim->getCurrentSpell(CURRENT_CHANNELED_SPELL)->AddTime(school);
        else if (victim->getCurrentSpell(CURRENT_GENERIC_SPELL) != nullptr && victim->getCurrentSpell(CURRENT_GENERIC_SPELL)->getCastTimeLeft() > 0)
            victim->getCurrentSpell(CURRENT_GENERIC_SPELL)->AddTime(school);
    }

    // Creature emote on critical spell damage
    if (victim->isCreature() && !isPeriodic && dmgInfo.isCritical && dmgInfo.realDamage > 0)
    {
        const auto creatureTarget = static_cast<Creature*>(victim);
        if (creatureTarget->GetCreatureProperties()->Rank != ELITE_WORLDBOSS)
            creatureTarget->emote(EMOTE_ONESHOT_WOUNDCRITICAL);
    }

    if (dmgInfo.resistedDamage == dmgInfo.realDamage && dmgInfo.absorbedDamage == 0)
    {
        // Hackfix from legacy method
        if (victim->isPlayer())
        {
            const auto pVictim = static_cast<Player*>(victim);
            if (pVictim->m_RegenManaOnSpellResist > 0)
            {
                const auto maxMana = pVictim->getMaxPower(POWER_TYPE_MANA);
                const auto amount = static_cast<uint32_t>(maxMana * pVictim->m_RegenManaOnSpellResist);

                pVictim->energize(pVictim, 29442, amount, POWER_TYPE_MANA);
            }
        }
    }

    // Hackfix from legacy method
    if (spellInfo->getSchoolMask() & SCHOOL_MASK_SHADOW)
    {
        if (victim->isAlive() && isCreatureOrPlayer())
        {
            //Shadow Word:Death
            if (spellId == 32379 || spellId == 32996 || spellId == 48157 || spellId == 48158)
            {
                auto backfireAmount = dmgInfo.realDamage + dmgInfo.absorbedDamage;
                static_cast<Unit*>(this)->addSimpleDamageBatchEvent(backfireAmount, static_cast<Unit*>(this), spellInfo);
            }
        }
    }

    return dmgInfo;
}

DamageInfo Object::doSpellHealing(Unit* victim, uint32_t spellId, float_t amt, bool isTriggered/* = false*/, bool isPeriodic/* = false*/, bool isLeech/* = false*/, std::optional<float> critChance/* = std::nullopt*/, Spell* spell/* = nullptr*/, Aura* aur/* = nullptr*/, AuraEffectModifier* aurEff/* = nullptr*/)
{
    if (victim == nullptr || !victim->isAlive())
        return DamageInfo();

    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
        return DamageInfo();

    float_t heal = amt;
    const auto school = spellInfo->getFirstSchoolFromSchoolMask();

    // Create damage info
    DamageInfo dmgInfo;
    dmgInfo.schoolMask = SchoolMask(spellInfo->getSchoolMask());
    dmgInfo.isHeal = true;
    dmgInfo.isPeriodic = isPeriodic;

    // Setup proc flags
    if (!isPeriodic)
    {
        switch (spellInfo->getDmgClass())
        {
            case SPELL_DMG_TYPE_NONE:
                dmgInfo.attackerProcFlags |= PROC_ON_DONE_POSITIVE_SPELL_DAMAGE_CLASS_NONE;
                dmgInfo.victimProcFlags |= PROC_ON_TAKEN_POSITIVE_SPELL_DAMAGE_CLASS_NONE;
                break;
            case SPELL_DMG_TYPE_MAGIC:
                dmgInfo.attackerProcFlags |= PROC_ON_DONE_POSITIVE_SPELL_DAMAGE_CLASS_MAGIC;
                dmgInfo.victimProcFlags |= PROC_ON_TAKEN_POSITIVE_SPELL_DAMAGE_CLASS_MAGIC;
                break;
            default:
                break;
        }
    }
    else
    {
        dmgInfo.attackerProcFlags |= PROC_ON_DONE_PERIODIC;
        dmgInfo.victimProcFlags |= PROC_ON_TAKEN_PERIODIC;
    }

    // Hackfixes from legacy method
    if (isCreatureOrPlayer())
    {
        const auto casterUnit = static_cast<Unit*>(this);
        switch (spellInfo->getId())
        {
            //SPELL_HASH_LESSER_HEALING_WAVE
            case 8004:
            case 8008:
            case 8010:
            case 10466:
            case 10467:
            case 10468:
            case 25420:
            case 27624:
            case 28849:
            case 28850:
            case 44256:
            case 46181:
            case 49275:
            case 49276:
            case 49309:
            case 66055:
            case 68115:
            case 68116:
            case 68117:
            case 75366:
            //SPELL_HASH_HEALING_WAVE
            case 331:
            case 332:
            case 547:
            case 913:
            case 939:
            case 959:
            case 8005:
            case 10395:
            case 10396:
            case 11986:
            case 12491:
            case 12492:
            case 15982:
            case 25357:
            case 25391:
            case 25396:
            case 26097:
            case 38330:
            case 43548:
            case 48700:
            case 49272:
            case 49273:
            case 51586:
            case 52868:
            case 55597:
            case 57785:
            case 58980:
            case 59083:
            case 60012:
            case 61569:
            case 67528:
            case 68318:
            case 69958:
            case 71133:
            case 75382:
            {
                //Tidal Waves
                casterUnit->removeAllAurasById(53390, casterUnit->getGuid());
            }
            //SPELL_HASH_CHAIN_HEAL
            case 1064:
            case 10622:
            case 10623:
            case 14900:
            case 15799:
            case 16367:
            case 25422:
            case 25423:
            case 33642:
            case 41114:
            case 42027:
            case 42477:
            case 43527:
            case 48894:
            case 54481:
            case 55458:
            case 55459:
            case 59473:
            case 69923:
            case 70425:
            case 71120:
            case 75370:
            {
                //Maelstrom Weapon
                casterUnit->removeAllAurasById(53817, casterUnit->getGuid());
            } break;
            case 54172: //Paladin - Divine Storm heal effect
            {
                int dmg = (int)CalculateDamage(casterUnit, victim, MELEE, sSpellMgr.getSpellInfo(53385));    //1 hit
                int target = 0;

                for (const auto& itr : casterUnit->getInRangeObjectsSet())
                {
                    if (itr)
                    {
                        auto obj = itr;
                        if (itr->isCreatureOrPlayer() && static_cast<Unit*>(itr)->isAlive() && obj->isInRange(casterUnit, 8) && casterUnit->isInSamePhase(itr))
                        {
                            // TODO: fix me!

                            //did_hit_result = Spell::DidHit(sSpellMgr.getSpellInfo(53385)->getEffect(0), static_cast<Unit*>(itr));
                            //if (did_hit_result == SPELL_DID_HIT_SUCCESS)
                                target++;
                        }
                    }
                }
                if (target > 4)
                    target = 4;

                heal = static_cast<float_t>((dmg * target) >> 2);   // 25%
            } break;
            default:
                break;
        }
    }

    // Check if heal can crit
    if (auto* const thisUnit = ToUnit(); thisUnit != nullptr && heal > 0.0f)
    {
        // If the crit chance is pre calculated, do not alter it pre-WoD
        // Patch 6.0.2: "Periodic damage and healing effects now dynamically recalculate
        // their damage, healing, critical chance and multipliers on every tick."
        if ((!critChance.has_value() || WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD)) &&
            !(spellInfo->getAttributesExB() & ATTRIBUTESEXB_CANT_CRIT))
        {
            if (isPeriodic)
            {
                // For periodic effects use aura's own crit chance
                if (aur != nullptr)
                    critChance = aur->getCritChance();
            }
            else if (spell != nullptr)
            {
                critChance = thisUnit->getSpellCriticalChanceDone(spellInfo, spell, nullptr);
            }
        }

        dmgInfo.isCritical = Util::checkChance(critChance.value_or(0.0f));
        dmgInfo.critChance = critChance;

        // Get critical spell heal bonus
        if (dmgInfo.isCritical)
            heal = thisUnit->getCriticalHealBonusForSpell(heal, spell, aur);
    }

    if (heal < 0.0f)
        heal = 0.0f;

    // For periodic auras convert the float amount to integer and save the heal fraction for next tick
    // but skip leech effects because the damage part only uses fractions
    if (isPeriodic && !isLeech && aur != nullptr && aurEff != nullptr)
    {
        heal += aurEff->getEffectDamageFraction();
        if (aur->getTimeLeft() >= aurEff->getEffectAmplitude())
        {
            dmgInfo.fullDamage = static_cast<int32_t>(heal);
            aurEff->setEffectDamageFraction(heal - dmgInfo.fullDamage);
        }
        else
        {
            // In case this is the last tick, just round the value
            dmgInfo.fullDamage = Util::float2int32(heal);
        }
    }
    else
    {
        // If this is a direct heal spell just round the value
        dmgInfo.fullDamage = Util::float2int32(heal);
    }

    dmgInfo.realDamage = dmgInfo.fullDamage;

    ///\ todo: implement absorbed heal (aura effect 301)
    dmgInfo.absorbedDamage = 0;

    // Calculate estimated overheal amount
    const auto overHeal = victim->calculateEstimatedOverHealForCombatLog(dmgInfo.realDamage);

    // Send packet
    if (isPeriodic && aurEff != nullptr && isCreatureOrPlayer())
    {
        const auto wasPacketSent = victim->sendPeriodicAuraLog(GetNewGUID(), victim->GetNewGUID(), spellInfo, dmgInfo.realDamage, overHeal, dmgInfo.absorbedDamage, 0, aurEff->getAuraEffectType(), dmgInfo.isCritical);

        // In case periodic log couldn't be sent, send normal spell log
        // Required for leech auras
        if (!wasPacketSent)
            victim->sendSpellHealLog(this, victim, spellId, dmgInfo.realDamage, dmgInfo.isCritical, overHeal, dmgInfo.absorbedDamage);
    }
    else
    {
        victim->sendSpellHealLog(this, victim, spellId, dmgInfo.realDamage, dmgInfo.isCritical, overHeal, dmgInfo.absorbedDamage);
    }

    // Create healing health batch
    auto healthBatch = std::make_unique<HealthBatchEvent>();
    healthBatch->caster = dynamic_cast<Unit*>(this); // can be nullptr
    healthBatch->damageInfo = dmgInfo;
    healthBatch->isPeriodic = isPeriodic;
    healthBatch->isHeal = true;
    healthBatch->spellInfo = spellInfo;

    victim->addHealthBatchEvent(std::move(healthBatch));

    if (isCreatureOrPlayer())
    {
        const auto casterUnit = dynamic_cast<Unit*>(this);

        if (casterUnit != victim)
        {
            // Caster should enter combat if target is in combat
            // Periodic healing can also put caster in combat
            if (spell == nullptr)
            {
                casterUnit->getCombatHandler().onFriendlyAction(victim);
                victim->getCombatHandler().takeCombatAction(casterUnit, true);
            }

            const auto _spellInfo = spell != nullptr ? spell->getSpellInfo() : spellInfo;
            victim->getThreatManager().forwardThreatForAssistingMe(casterUnit, static_cast<float_t>(dmgInfo.realDamage / 2), _spellInfo);
        }

        // Handle procs
        victim->handleProc(dmgInfo.victimProcFlags, casterUnit, spellInfo, dmgInfo, isTriggered);
        // If called from spell class, handle caster's procs when spell has finished all targets
        if (spell == nullptr)
            casterUnit->handleProc(dmgInfo.attackerProcFlags, victim, spellInfo, dmgInfo, isTriggered);
    }

    if (isPlayer())
    {
        const auto plr = static_cast<Player*>(this);

        plr->m_lastHealSpell = spellInfo;
        plr->m_castedAmount[school] = dmgInfo.realDamage;
    }

    victim->removeAurasByHeal();
    return dmgInfo;
}

void Object::_UpdateSpells(uint32_t time)
{
    // Remove garbage
    removeGarbageSpells();

    // Update autorepeat spells
    if (m_currentSpell[CURRENT_AUTOREPEAT_SPELL] != nullptr && isPlayer())
        static_cast<Player*>(this)->updateAutoRepeatSpell();

    // Update traveling spells
    for (auto travelingSpellItr = m_travelingSpells.begin(); travelingSpellItr != m_travelingSpells.end();)
    {
        auto& spellItr = *travelingSpellItr;

        // Remove finished spells from list
        // They will be deleted on next update tick
        if (spellItr.first == nullptr || spellItr.second)
        {
            addGarbageSpell(spellItr.first);
            travelingSpellItr = m_travelingSpells.erase(travelingSpellItr);
            continue;
        }

        spellItr.first->update(time);
        ++travelingSpellItr;
    }

    // Update current spells
    for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
    {
        if (m_currentSpell[i] != nullptr)
        {
            // Remove finished spells from object's current spell array
            // If the spell is in finished state, it's already in garbage collector
            if (m_currentSpell[i]->getState() == SPELL_STATE_FINISHED)
            {
                m_currentSpell[i] = nullptr;
            }
            // Move traveling spells out from current spells
            else if (m_currentSpell[i]->getState() == SPELL_STATE_TRAVELING)
            {
                addTravelingSpell(m_currentSpell[i]);
                m_currentSpell[i] = nullptr;
            }
            // Update spells with other state
            else
            {
                m_currentSpell[i]->update(time);
            }
        }
    }
}

void Object::addTravelingSpell(Spell* spell)
{
    m_travelingSpells.insert(std::make_pair(spell, false));
}

void Object::removeTravelingSpell(Spell* spell)
{
    auto itr = m_travelingSpells.find(spell);
    if (itr != m_travelingSpells.end())
        (*itr).second = true;
    else
        addGarbageSpell(spell);
}

void Object::addGarbageSpell(Spell* spell)
{
    std::lock_guard<std::mutex> lock(m_garbageMutex);

    m_garbageSpells.push_back(spell);
}

void Object::removeGarbageSpells()
{
    std::lock_guard<std::mutex> lock(m_garbageMutex);

    for (auto itr = m_garbageSpells.begin(); itr != m_garbageSpells.end();)
    {
        delete *itr;
        itr = m_garbageSpells.erase(itr);
    }
}

void Object::removeSpellModifierFromCurrentSpells(AuraEffectModifier const* aura)
{
    for (auto& curSpell : m_currentSpell)
    {
        if (curSpell == nullptr)
            continue;

        curSpell->removeUsedSpellModifier(aura);
    }

    for (auto& travelSpell : m_travelingSpells)
    {
        travelSpell.first->removeUsedSpellModifier(aura);
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Legacy in-range query API backed by SpatialIndex
namespace
{
    float getLegacyInRangeQueryDistance()
    {
        const int cells = std::max<int>(1, static_cast<int>(worldConfig.server.mapCellNumber));
        return static_cast<float>(cells) * visibility::Cell::Size;
    }

    bool isValidLegacyInRangeResult(const Object* self, const Object* obj)
    {
        return obj != nullptr && obj != self;
    }
}

void Object::onRemoveInRangeObject(Object* /*pObj*/)
{
}

std::vector<Object*> Object::getInRangeObjectsSet() const
{
    std::vector<Object*> out;

    if (!IsInWorld() || m_WorldMap == nullptr)
        return out;

    m_WorldMap->getSpatialIndex().collectObjectsInRange<Object>(
        GetPosition(),
        getLegacyInRangeQueryDistance(),
        out);

    out.erase(std::remove_if(out.begin(), out.end(), [this](Object* obj)
    {
        return !isValidLegacyInRangeResult(this, obj);
    }), out.end());

    return out;
}

bool Object::hasInRangeObjects() const
{
    return getInRangeObjectsCount() != 0;
}

size_t Object::getInRangeObjectsCount() const
{
    return getInRangeObjectsSet().size();
}

bool Object::isObjectInInRangeObjectsSet(Object* pObj) const
{
    if (!pObj || pObj == this)
        return false;

    const auto objects = getInRangeObjectsSet();
    return std::find(objects.begin(), objects.end(), pObj) != objects.end();
}

std::vector<Object*> Object::getInRangePlayersSet() const
{
    std::vector<Object*> out;

    if (!IsInWorld() || m_WorldMap == nullptr)
        return out;

    std::vector<Player*> players;
    m_WorldMap->getSpatialIndex().collectObjectsInRange<Player>(
        GetPosition(),
        getLegacyInRangeQueryDistance(),
        players);

    out.reserve(players.size());
    for (Player* player : players)
    {
        if (isValidLegacyInRangeResult(this, player))
            out.push_back(player);
    }

    return out;
}

size_t Object::getInRangePlayersCount() const
{
    return getInRangePlayersSet().size();
}

std::vector<Object*> Object::getInRangeOppositeFactionSet() const
{
    std::vector<Object*> out;
    const auto objects = getInRangeObjectsSet();

    out.reserve(objects.size());
    for (Object* obj : objects)
    {
        if (!obj)
            continue;

        if (!(obj->isCreatureOrPlayer() || obj->isGameObject()))
            continue;

        if (isHostileTo(obj))
            out.push_back(obj);
    }

    return out;
}

bool Object::isObjectInInRangeOppositeFactionSet(Object* pObj) const
{
    if (!pObj || pObj == this)
        return false;

    if (!(pObj->isCreatureOrPlayer() || pObj->isGameObject()))
        return false;

    return isObjectInInRangeObjectsSet(pObj) && isHostileTo(pObj);
}

std::vector<Object*> Object::getInRangeSameFactionSet() const
{
    std::vector<Object*> out;
    const auto objects = getInRangeObjectsSet();

    out.reserve(objects.size());
    for (Object* obj : objects)
    {
        if (!obj)
            continue;

        if (!(obj->isCreatureOrPlayer() || obj->isGameObject()))
            continue;

        if (isFriendlyTo(obj))
            out.push_back(obj);
    }

    return out;
}

bool Object::isObjectInInRangeSameFactionSet(Object* pObj) const
{
    if (!pObj || pObj == this)
        return false;

    if (!(pObj->isCreatureOrPlayer() || pObj->isGameObject()))
        return false;

    return isObjectInInRangeObjectsSet(pObj) && isFriendlyTo(pObj);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Object faction

void Object::setServersideFaction()
{
    WDB::Structures::FactionTemplateEntry const* faction_template = nullptr;

    if (const auto* const unitSelf = ToUnit())
    {
        faction_template = sFactionTemplateStore.lookupEntry(unitSelf->getFactionTemplate());
        if (faction_template == nullptr)
            sLogger.failure("Unit does not have a valid faction. Faction: {} set to Entry: {}", unitSelf->getFactionTemplate(), getEntry());
    }
    else if (const auto* const objSelf = ToGameObject())
    {
        uint32_t go_faction_id = objSelf->getFactionTemplate();
        faction_template = sFactionTemplateStore.lookupEntry(go_faction_id);
        if (go_faction_id != 0)         // faction = 0 means it has no faction.
        {
            if (faction_template == nullptr)
            {
                sLogger.failure("GameObject does not have a valid faction. Faction: {} set to Entry: {}", objSelf->getFactionTemplate(), getEntry());
            }
        }
    }

    //this solution looks a bit off, but our db is not perfect and this prevents some crashes.
    m_factionTemplate = faction_template;
    if (m_factionTemplate == nullptr)
    {
        m_factionTemplate = sFactionTemplateStore.lookupEntry(0);
        m_factionEntry = sFactionStore.lookupEntry(0);
    }
    else
    {
        m_factionEntry = sFactionStore.lookupEntry(m_factionTemplate->faction);
    }
}

uint32_t Object::getServersideFaction() const
{
    return m_factionTemplate->faction;
}

WDB::Structures::FactionTemplateEntry const* Object::getServersideFactionTemplate() const
{
    return m_factionTemplate;
}

WDB::Structures::FactionEntry const* Object::getServersideFactionEntry() const
{
    return m_factionEntry;
}

// Faction code needs to access the real player owner for object
// e.g. for Fire Elemental Totem getUnitOwner is the totem, not shaman, and therefore getPlayerOwner returns nullptr
static Player const* getRealPlayerOwnerFor(Object const* object)
{
    if (object == nullptr)
        return nullptr;
    if (const auto* const unitOwner = object->getUnitOwner())
        return unitOwner->getPlayerOwnerOrSelf();
    return object->ToPlayer();
}

Standing Object::getFactionStandingWith(Object const* target) const
{
    if (target == nullptr)
        return Standing::NEUTRAL;

    if (this == target)
        return Standing::FRIENDLY;

    const auto* const unitSelfOwner = getUnitOwnerOrSelf();
    const auto* const unitTargetOwner = target->getUnitOwnerOrSelf();
    if (unitSelfOwner == unitTargetOwner)
        return Standing::FRIENDLY;

    const auto* const playerSelfOwner = getRealPlayerOwnerFor(this);
    const auto* const playerTargetOwner = getRealPlayerOwnerFor(target);

    if (playerSelfOwner != nullptr)
    {
        // Check for forced reputation
        if (const auto forcedReputation = playerSelfOwner->getForcedReputationRank(target->m_factionTemplate))
            return forcedReputation.value();

        // Check if neutral guard can attack player
        if (unitTargetOwner != nullptr && unitTargetOwner->getAIInterface()->isGuard())
        {
            if (playerSelfOwner->hasPlayerFlags(PLAYER_FLAG_PVP_GUARD_ATTACKABLE))
                return Standing::HOSTILE;
        }

        if (playerTargetOwner != nullptr)
        {
            // Check duel
            if (playerSelfOwner->getDuelPlayer() == playerTargetOwner && playerSelfOwner->getDuelState() == DUEL_STATE_STARTED)
                return Standing::HOSTILE;

            // Check group
            if (playerSelfOwner->getGroup() != nullptr && playerSelfOwner->getGroup() == playerTargetOwner->getGroup())
                return Standing::FRIENDLY;
        }
    }
    else if (playerTargetOwner != nullptr)
    {
        // Check for forced reputation
        if (const auto forcedReputation = playerTargetOwner->getForcedReputationRank(m_factionTemplate))
            return forcedReputation.value();

        // Check if neutral guard can attack player
        if (unitSelfOwner != nullptr && unitSelfOwner->getAIInterface()->isGuard())
        {
            if (playerTargetOwner->hasPlayerFlags(PLAYER_FLAG_PVP_GUARD_ATTACKABLE))
                return Standing::HOSTILE;
        }
    }

    if (unitSelfOwner != nullptr && unitTargetOwner != nullptr)
    {
        if (unitSelfOwner->isFfaPvpFlagSet() && unitTargetOwner->isFfaPvpFlagSet())
            return Standing::HOSTILE;

        if (playerSelfOwner != nullptr)
        {
            if (unitTargetOwner->m_factionEntry != nullptr && unitTargetOwner->m_factionEntry->canHaveReputation())
            {
                // Check if hostile with faction
                if (playerSelfOwner->isHostileBasedOnReputation(unitTargetOwner->m_factionEntry, true))
                    return Standing::HOSTILE;

                return Standing::FRIENDLY;
            }
        }

        if (playerTargetOwner != nullptr)
        {
            if (m_factionEntry != nullptr && m_factionEntry->canHaveReputation())
            {
                auto standing = playerTargetOwner->getFactionStandingRank(m_factionEntry->id);
                // If at war with faction, standing cannot be higher than neutral
                if (playerTargetOwner->isHostileBasedOnReputation(m_factionEntry, true))
                    standing = std::min(Standing::NEUTRAL, standing);
                return standing;
            }
        }
    }

    if (m_factionTemplate == nullptr || target->m_factionTemplate == nullptr)
        return Standing::NEUTRAL;

    // Neutral by default
    auto standing = Standing::NEUTRAL;

    for (uint8_t i = 0; i < WDB::Structures::maxFactionRelations; ++i)
    {
        if (target->m_factionTemplate->faction != 0)
        {
            if (m_factionTemplate->enemyFaction[i] == target->m_factionTemplate->faction)
            {
                standing = Standing::HOSTILE;
                break;
            }

            if (m_factionTemplate->friendFaction[i] == target->m_factionTemplate->faction)
            {
                standing = Standing::FRIENDLY;
                break;
            }
        }

        if (m_factionTemplate->faction != 0)
        {
            if (target->m_factionTemplate->enemyFaction[i] == m_factionTemplate->faction)
            {
                standing = Standing::HOSTILE;
                break;
            }

            if (target->m_factionTemplate->friendFaction[i] == m_factionTemplate->faction)
            {
                standing = Standing::FRIENDLY;
                break;
            }
        }
    }

    if ((m_factionTemplate->hostileMask & target->m_factionTemplate->ourMask) ||
        (m_factionTemplate->ourMask & target->m_factionTemplate->hostileMask))
        standing = Standing::HOSTILE;

    if (m_factionTemplate->friendlyMask & target->m_factionTemplate->ourMask ||
        m_factionTemplate->ourMask & target->m_factionTemplate->friendlyMask)
        standing = Standing::FRIENDLY;

    if (m_factionTemplate->factionFlags & WDB::Structures::FACTION_TEMPLATE_FLAG_HOSTILE_BY_DEFAULT)
        standing = Standing::HOSTILE;

    return standing;
}

bool Object::isHostileTo(Object const* target) const
{
    return getFactionStandingWith(target) <= Standing::HOSTILE;
}

bool Object::isFriendlyTo(Object const* target) const
{
    return getFactionStandingWith(target) >= Standing::FRIENDLY;
}

bool Object::isNeutralTo(Object const* target) const
{
    if (target == nullptr || target->m_factionTemplate == nullptr || m_factionTemplate == nullptr)
        return false;

    return !(m_factionTemplate->hostileMask & target->m_factionTemplate->ourMask) && !(m_factionTemplate->friendlyMask & target->m_factionTemplate->ourMask);
}

bool Object::isNeutralToAll() const
{
    if (m_factionTemplate == nullptr || m_factionEntry == nullptr)
        return true;

    if (m_factionEntry->reputationIndex >= 0)
        return false;

    return m_factionTemplate->isNeutralToAll();
}

bool Object::isValidAttackableTarget(Object const* target, SpellInfo const* bySpell/* = nullptr*/, bool requireVisibility/* = true*/) const
{
    if (target == nullptr || !target->IsInWorld())
        return false;

    const auto standingToTarget = getFactionStandingWith(target);
    if (standingToTarget >= Standing::FRIENDLY)
        return false;

    const auto targetStandingToSelf = target->getFactionStandingWith(this);
    if (targetStandingToSelf >= Standing::FRIENDLY)
        return false;

    const auto* const unitSelf = ToUnit();
    const auto* const unitTarget = target->ToUnit();

    if (unitSelf != nullptr)
    {
        if (unitSelf->hasUnitFlags(UNIT_FLAG_MOUNTED_TAXI | UNIT_FLAG_NOT_SELECTABLE))
            return false;

        // What cannot be seen, cannot be attacked
        if (requireVisibility && (bySpell == nullptr || !bySpell->hasAttribute(ATTRIBUTESEXF_CAN_TARGET_INVISIBLE)))
        {
            auto skipVisibilityCheck = false;
            if (bySpell != nullptr)
            {
                // Area spells can hit targets that cannot be seen
                const auto spellTargetMask = bySpell->getRequiredTargetMask(true);
                if (spellTargetMask & SPELL_TARGET_AREA_MASK && !(spellTargetMask & SPELL_TARGET_AREA_CURTARGET))
                    skipVisibilityCheck = true;
            }

            if (!skipVisibilityCheck)
            {
                if (!unitSelf->canSee(target))
                    return false;
            }
            else
            {
                // Check for map and phase though
                if (!IsInWorld() || GetMapId() != target->GetMapId())
                    return false;
                if (!isInSamePhase(target))
                    return false;
            }
        }

        if (const auto* const creatureSelf = ToCreature())
        {
            if (creatureSelf->GetCreatureProperties()->typeFlags & CREATURE_FLAG1_PARTY_MEMBER)
                return false;
        }

        // Own vehicle or passengers cannot be attacked
        if (unitSelf->getVehicle() != nullptr && unitTarget != nullptr)
        {
            if (unitSelf->isOnVehicle(unitTarget))
                return false;

            if (unitSelf->getVehicleBase()->isOnVehicle(unitTarget))
                return false;
        }
    }

    if (unitTarget != nullptr)
    {
        if (unitTarget->hasUnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_ALIVE | UNIT_FLAG_MOUNTED_TAXI | UNIT_FLAG_NOT_SELECTABLE))
            return false;

        if (unitTarget->hasUnitStateFlag(UNIT_STATE_UNATTACKABLE))
            return false;

        // Permanently invisible units
        if (unitTarget->getInvisibilityLevel(INVIS_FLAG_NEVER_VISIBLE) > 0)
            return false;

        // Dead units cannot be attacked
        if (bySpell == nullptr || !bySpell->isCastableOnDeadTarget())
        {
            if (!unitTarget->isAlive())
                return false;
        }

        // Gamemasters cannot be attacked
        if (const auto* const playerTarget = unitTarget->ToPlayer())
        {
            if (playerTarget->isGMFlagSet())
                return false;

            if (playerTarget->m_isGmInvisible)
                return false;
        }

        const auto* const unitOwner = getUnitOwnerOrSelf();
        if (unitOwner != nullptr)
        {
            // Check if unit can enter combat with players
            if (unitOwner->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitTarget->getAIInterface()->isIgnoringPlayerCombat())
                return false;
            if (unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitOwner->getAIInterface()->isIgnoringPlayerCombat())
                return false;

            // Check if unit can enter combat with creatures
            if (!unitOwner->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitTarget->getAIInterface()->isIgnoringCreatureCombat())
                return false;
            if (!unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitOwner->getAIInterface()->isIgnoringCreatureCombat())
                return false;

            // Check for sanctuary flag in pvp combat
            if (unitOwner->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE))
            {
                if (unitOwner->isSanctuaryFlagSet() || unitTarget->isSanctuaryFlagSet())
                    return false;
            }
        }

        // Pure creature targets are valid as long as either one of creatures is hostile
        if (unitOwner == nullptr || !unitOwner->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE))
        {
            if (!unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE))
                return standingToTarget <= Standing::HOSTILE || targetStandingToSelf <= Standing::HOSTILE;
        }
    }

    const auto* const playerOwner = getRealPlayerOwnerFor(this);
    const auto* const targetPlayerOwner = getRealPlayerOwnerFor(target);

    // Player vs Creature
    if (playerOwner != nullptr && targetPlayerOwner == nullptr)
    {
        // Neutral guard can attack if player is flagged
        if (unitTarget != nullptr && unitTarget->getAIInterface()->isGuard())
        {
            if (playerOwner->hasPlayerFlags(PLAYER_FLAG_PVP_GUARD_ATTACKABLE))
                return true;
        }

        // Reputation check
        if (!playerOwner->getForcedReputationRank(target->m_factionTemplate).has_value())
        {
            if (target->m_factionEntry != nullptr && target->m_factionEntry->canHaveReputation())
            {
                if (!playerOwner->isHostileBasedOnReputation(target->m_factionEntry, true))
                    return false;
            }
        }
    }
    // Creature vs Player
    else if (playerOwner == nullptr && targetPlayerOwner != nullptr)
    {
        // Neutral guard can attack if player is flagged
        if (unitSelf != nullptr && unitSelf->getAIInterface()->isGuard())
        {
            if (targetPlayerOwner->hasPlayerFlags(PLAYER_FLAG_PVP_GUARD_ATTACKABLE))
                return true;
        }

        // Reputation check
        if (!targetPlayerOwner->getForcedReputationRank(m_factionTemplate).has_value())
        {
            if (m_factionEntry != nullptr && m_factionEntry->canHaveReputation())
            {
                if (!targetPlayerOwner->isHostileBasedOnReputation(m_factionEntry, true))
                    return false;
            }
        }
    }

    // Player vs Player check
    if (playerOwner != nullptr && targetPlayerOwner != nullptr)
    {
        if (targetPlayerOwner->isPvpFlagSet())
            return true;

        if (playerOwner->isFfaPvpFlagSet() && targetPlayerOwner->isFfaPvpFlagSet())
            return true;

        if (playerOwner->getDuelPlayer() == targetPlayerOwner && playerOwner->getDuelState() == DUEL_STATE_STARTED)
            return true;

        return false;
    }

    return true;
}

bool Object::isValidAssistableTarget(Object const* target, SpellInfo const* bySpell/* = nullptr*/) const
{
    if (target == nullptr || !target->IsInWorld())
        return false;

    if (this == target)
        return true;

    const auto isCreaturePartyMember = ToCreature() && ToCreature()->GetCreatureProperties()->typeFlags & CREATURE_FLAG1_PARTY_MEMBER;

    if (getFactionStandingWith(target) <= Standing::UNFRIENDLY && !isCreaturePartyMember)
        return false;

    if (target->getFactionStandingWith(this) <= Standing::UNFRIENDLY && !isCreaturePartyMember)
        return false;

    const auto* const unitSelf = ToUnit();
    const auto* const unitTarget = target->ToUnit();

    if (unitSelf != nullptr)
    {
        // What cannot be seen, cannot be assisted
        if (bySpell == nullptr || !bySpell->hasAttribute(ATTRIBUTESEXF_CAN_TARGET_INVISIBLE))
        {
            auto skipVisibilityCheck = false;
            if (bySpell != nullptr)
            {
                // Area spells can hit targets that cannot be seen
                const auto spellTargetMask = bySpell->getRequiredTargetMask(true);
                if (spellTargetMask & SPELL_TARGET_AREA_MASK && !(spellTargetMask & SPELL_TARGET_AREA_CURTARGET))
                    skipVisibilityCheck = true;
            }

            if (!skipVisibilityCheck)
            {
                if (!unitSelf->canSee(target))
                    return false;
            }
            else
            {
                // Check for map and phase though
                if (!IsInWorld() || GetMapId() != target->GetMapId())
                    return false;
                if (!isInSamePhase(target))
                    return false;
            }
        }

        // Own vehicle or passengers cannot be assisted
        if (unitSelf->getVehicle() != nullptr && unitTarget != nullptr)
        {
            if (unitSelf->isOnVehicle(unitTarget))
                return false;

            if (unitSelf->getVehicleBase()->isOnVehicle(unitTarget))
                return false;
        }
    }

    if (unitTarget != nullptr)
    {
        if (unitTarget->hasUnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_ALIVE | UNIT_FLAG_MOUNTED_TAXI | UNIT_FLAG_NOT_SELECTABLE))
            return false;

        if (unitTarget->hasUnitStateFlag(UNIT_STATE_UNATTACKABLE))
            return false;

        // Permanently invisible units
        if (unitTarget->getInvisibilityLevel(INVIS_FLAG_NEVER_VISIBLE) > 0)
            return false;

        // Dead units cannot be assisted
        if (bySpell == nullptr || !bySpell->isCastableOnDeadTarget())
        {
            if (!unitTarget->isAlive())
                return false;
        }

        // Gamemasters cannot be assisted
        if (const auto* const playerTarget = unitTarget->ToPlayer())
        {
            if (playerTarget->isGMFlagSet())
                return false;

            if (playerTarget->m_isGmInvisible)
                return false;
        }

        if (unitSelf != nullptr)
        {
            // Check if unit can enter combat with players
            if (unitSelf->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitTarget->getAIInterface()->isIgnoringPlayerCombat())
                return false;
            if (unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitSelf->getAIInterface()->isIgnoringPlayerCombat())
                return false;

            // Check if unit can enter combat with creatures
            if (!unitSelf->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitTarget->getAIInterface()->isIgnoringCreatureCombat())
                return false;
            if (!unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE) && unitSelf->getAIInterface()->isIgnoringCreatureCombat())
                return false;

            // FFA flagged cannot be assisted if unit is not flagged for it
            if (!unitSelf->isFfaPvpFlagSet() && unitTarget->isFfaPvpFlagSet())
                return false;

            // Prevent assisting from inside sanctuary zone
            if (unitTarget->isPvpFlagSet() && unitTarget->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE))
            {
                if (unitSelf->isSanctuaryFlagSet() && !unitTarget->isSanctuaryFlagSet())
                    return false;
            }
        }
    }

    const auto* const playerOwner = getRealPlayerOwnerFor(this);
    const auto* const targetPlayerOwner = getRealPlayerOwnerFor(target);

    // Player vs Player check
    if (playerOwner != nullptr && targetPlayerOwner != nullptr)
    {
        // A dueling player cannot be assisted
        if (playerOwner != targetPlayerOwner && targetPlayerOwner->getDuelPlayer() != nullptr)
            return false;
    }
    // Player vs Creature check
    else if (playerOwner != nullptr && unitTarget != nullptr)
    {
        // Player can only assist creature if it's pvp flagged or has a special type flag
        if (!unitTarget->isPvpFlagSet())
        {
            if (const auto* const creatureTarget = unitTarget->ToCreature())
                return creatureTarget->GetCreatureProperties()->typeFlags & (CREATURE_FLAG1_PARTY_MEMBER | CREATURE_FLAG1_AID_PLAYERS);
            return false;
        }
    }

    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Owner
Unit* Object::getUnitOwner() { return nullptr; }
Unit const* Object::getUnitOwner() const { return nullptr; }
Unit* Object::getUnitOwnerOrSelf() { return getUnitOwner(); }
Unit const* Object::getUnitOwnerOrSelf() const { return getUnitOwner(); }
Player* Object::getPlayerOwner() { return nullptr; }
Player const* Object::getPlayerOwner() const { return nullptr; }
Player* Object::getPlayerOwnerOrSelf() { return getPlayerOwner(); }
Player const* Object::getPlayerOwnerOrSelf() const { return getPlayerOwner(); }

//////////////////////////////////////////////////////////////////////////////////////////
// Misc
void Object::sendGameobjectDespawnAnim()
{
    SmsgGameobjectDespawnAnim sendPacket(this->getGuid());
    PacketBroadcast::sendToSet(*this, sendPacket);
}

//////////////////////////////////////////////////////////////////////////////////////////
// AGPL Starts

::WDB::Structures::AreaTableEntry const* Object::GetArea() const
{
    if (!IsInWorld())
        return nullptr;

    return MapManagement::AreaManagement::AreaStorage::getExactArea(getWorldMap(), GetPosition(), GetPhase());
}

void Object::_Create(uint32_t mapid, float x, float y, float z, float ang)
{
    m_mapId = mapid;
    obj_movement_info.mapId = mapid;
    m_position.changeCoords({ x, y, z, ang });
    m_spawnLocation.changeCoords({ x, y, z, ang });
    m_lastMapUpdatePosition.changeCoords({ x, y, z, ang });
}

// guid, mask and value of one field, the tail of a values update block
void Object::writeFieldUpdate(ByteBuffer& buf, uint32_t index, uint32_t value, Player* target, uint32_t mapId)
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
        buf << m_wowGuid.toGuid128(worldConfig.getGuidRealmId(), mapId);
    else
        buf << GetNewGUID();

    // 8.x+: the structure that holds the value
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_BfA))
    {
        UpdateMask fieldMask;
        fieldMask.SetCount(m_valuesCount);
        fieldMask.SetBit(index);
        ObjectUpdateUF::writeUpdateValues(this, target, fieldMask, buf);
        return;
    }

    uint32_t mBlocks = index / 32 + 1;
    buf << uint8_t(mBlocks);

    for (uint32_t dword_n = mBlocks - 1; dword_n; dword_n--)
        buf << uint32_t(0);

    buf << (((uint32_t)(1)) << (index % 32));
    buf << value;

    // 5.x to 7.x close the block with the dynamic values, a single 0 in 5.x
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
        writeEmptyDynamicValues(buf, m_objectTypeId);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        buf << static_cast<uint8_t>(0);
}

void Object::BuildFieldUpdatePacket(Player* Target, uint32_t Index, uint32_t Value)
{
    ByteBuffer buf(500);
    buf << uint8_t(UPDATETYPE_VALUES);
    writeFieldUpdate(buf, Index, Value, Target, Target->GetMapId());

    Target->getUpdateMgr().pushUpdateData(&buf, 1);
}

void Object::BuildFieldUpdatePacket(ByteBuffer* buf, uint32_t Index, uint32_t Value)
{
    *buf << uint8_t(UPDATETYPE_VALUES);
    writeFieldUpdate(*buf, Index, Value, nullptr, GetMapId());
}

uint32_t Object::BuildValuesUpdateBlockForPlayer(ByteBuffer* data, Player* target)
{
    UpdateMask updateMask;
    updateMask.SetCount(m_valuesCount);
    setUpdateBits(&updateMask, target);
    for (uint32_t x = 0; x < m_valuesCount; ++x)
    {
        if (updateMask.GetBit(x))
        {
            if (m_wowGuid.getNewGuidLen() > 0)
            {
                *data << uint8_t(UPDATETYPE_VALUES);              // update type == update
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
                    *data << m_wowGuid.toGuid128(worldConfig.getGuidRealmId(), target != nullptr ? target->GetMapId() : GetMapId());
                else
                    *data << m_wowGuid;

                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_BfA))
                    ObjectUpdateUF::writeUpdateValues(this, target, updateMask, *data);
                else
                    buildValuesUpdate(UPDATETYPE_VALUES, data, &updateMask, target);

                return 1;
            }

            sLogger.failure("Object::BuildValuesUpdateBlockForPlayer tried to add data for invalid guid!");
            return 0;
        }
    }

    return 0;
}

uint32_t Object::BuildValuesUpdateBlockForPlayer(ByteBuffer* buf, UpdateMask* mask)
{
    // returns: update count
    // update type == update
    if (m_wowGuid.getNewGuidLen() > 0)
    {
        *buf << uint8_t(UPDATETYPE_VALUES);
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
            *buf << m_wowGuid.toGuid128(worldConfig.getGuidRealmId(), GetMapId());
        else
            *buf << m_wowGuid;

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_BfA))
            ObjectUpdateUF::writeUpdateValues(this, nullptr, *mask, *buf);
        else
            buildValuesUpdate(UPDATETYPE_VALUES, buf, mask, nullptr);

        // 1 update.
        return 1;
    }

    sLogger.failure("Object::BuildValuesUpdateBlockForPlayer tried to add data for invalid guid!");
    return 0;
}

//////////////////////////////////////////////////////////////////////////////////////////
/// Build the Movement Data portion of the update packet Fills the data with this object's movement/speed info
///\todo rewrite this stuff, document unknown fields and flags


// MIT Start
void Object::buildMovementUpdate(ByteBuffer* data, uint16_t updateFlags, Player* target)
{
    // every client generation has its own block
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
        buildMovementUpdateModern(data, updateFlags, target);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        buildMovementUpdateMop(data, updateFlags, target);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        buildMovementUpdateCata(data, updateFlags, target);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        buildMovementUpdateWotLK(data, updateFlags, target);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        buildMovementUpdateTBC(data, updateFlags, target);
    else
        buildMovementUpdateClassic(data, updateFlags, target);
}

void Object::buildMovementUpdateClassic(ByteBuffer* data, uint16_t updateFlags, [[maybe_unused]] Player* target)
{
    *data << static_cast<uint8_t>(clientUpdateFlags(updateFlags, WoW::Expansion::_Vanilla));

    if (updateFlags & UPDATEFLAG_LIVING) //0x20
    {
        *data << toClientMovementFlags(obj_movement_info.getMovementFlags(), WoW::Expansion::_Vanilla);
        *data << Util::getMSTime();

        *data << float(m_position.x);
        *data << float(m_position.y);
        *data << float(m_position.z);
        *data << float(m_position.o);

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_TRANSPORT))
        {
            *data << uint64_t(obj_movement_info.transport_guid.getRawGuid()); // not packed, and no time behind the offsets
            *data << float(GetTransOffsetX());
            *data << float(GetTransOffsetY());
            *data << float(GetTransOffsetZ());
            *data << float(GetTransOffsetO());
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SWIMMING))
        {
            *data << obj_movement_info.pitch_rate;
        }

        *data << obj_movement_info.fall_time;

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_FALLING))
        {
            *data << obj_movement_info.jump_info.velocity;
            *data << obj_movement_info.jump_info.sinAngle;
            *data << obj_movement_info.jump_info.cosAngle;
            *data << obj_movement_info.jump_info.xyspeed;
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ELEVATION))
            *data << float(obj_movement_info.spline_elevation);

        if (Unit* unit = dynamic_cast<Unit*>(this))
        {
            *data << unit->getSpeedRate(TYPE_WALK, true);
            *data << unit->getSpeedRate(TYPE_RUN, true);
            *data << unit->getSpeedRate(TYPE_RUN_BACK, true);
            *data << unit->getSpeedRate(TYPE_SWIM, true);
            *data << unit->getSpeedRate(TYPE_SWIM_BACK, true);
            *data << unit->getSpeedRate(TYPE_TURN_RATE, true);
        }
        else //\todo Zyres: this is ridiculous... only units have these types, but this function is a mess so don't breake anything.
        {
            *data << float(2.5f);
            *data << float(7.0f);
            *data << float(4.5f);
            *data << float(4.722222f);
            *data << float(2.5f);
            *data << float(3.141594f);
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ENABLED))
        {
            if (Unit* unit = dynamic_cast<Unit*>(this))
                MovementMgr::PacketBuilder::WriteCreate(*unit->movespline, *data);
        }
    }
    else // No UPDATEFLAG_LIVING
    {
        if (updateFlags & UPDATEFLAG_HAS_POSITION) //0x40
        {
            if (updateFlags & UPDATEFLAG_TRANSPORT)
            {
                *data << float(GetTransOffsetX());
                *data << float(GetTransOffsetY());
                *data << float(GetTransOffsetZ());
                *data << float(GetTransOffsetO());
            }
            else
            {
                *data << float(m_position.x);
                *data << float(m_position.y);
                *data << float(m_position.z);
                *data << float(m_position.o);
            }
        }
    }

    if (updateFlags & UPDATEFLAG_LEGACY_GUID)
        *data << uint32_t(0x1);

    if (updateFlags & UPDATEFLAG_HAS_TARGET) // 0x4
        FastGUIDPack(*data, isCreatureOrPlayer() ? static_cast<Unit*>(this)->getTargetGuid() : 0);

    if (updateFlags & UPDATEFLAG_TRANSPORT) // 0x2
    {
        GameObject const* go = static_cast<GameObject*>(this);
        if (go && go->ToTransport())
            *data << uint32_t(go->getGOValue()->PathProgress);
        else
            *data << Util::getMSTime();
    }
}

void Object::buildMovementUpdateTBC(ByteBuffer* data, uint16_t updateFlags, [[maybe_unused]] Player* target)
{
    *data << static_cast<uint8_t>(clientUpdateFlags(updateFlags, WoW::Expansion::_TBC));

    if (updateFlags & UPDATEFLAG_LIVING)  //0x20
    {
        *data << toClientMovementFlags(obj_movement_info.getMovementFlags(), WoW::Expansion::_TBC);

        *data << uint8_t(toClientMovementFlags2(obj_movement_info.getMovementFlags2(), WoW::Expansion::_TBC));

        *data << Util::getMSTime();

        *data << float(m_position.x);
        *data << float(m_position.y);
        *data << float(m_position.z);
        *data << float(m_position.o);

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_TRANSPORT)) //0x0200
        {
            *data << obj_movement_info.transport_guid;
            *data << float(GetTransOffsetX());
            *data << float(GetTransOffsetY());
            *data << float(GetTransOffsetZ());
            *data << float(GetTransOffsetO());
            *data << uint32_t(GetTransTime());
        }

        if (obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING)) || obj_movement_info.hasMovementFlag2(MOVEFLAG2_ALLOW_PITCHING))   // 0x2000000+0x0200000 flying/swimming, || sflags & SMOVE_FLAG_ENABLE_PITCH
        {
            *data << obj_movement_info.pitch_rate;
        }

        *data << obj_movement_info.fall_time;

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_FALLING))   // 0x00001000
        {

            *data << obj_movement_info.jump_info.velocity;
            *data << obj_movement_info.jump_info.cosAngle;
            *data << obj_movement_info.jump_info.sinAngle;
            *data << obj_movement_info.jump_info.xyspeed;
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ELEVATION))
            *data << float(obj_movement_info.spline_elevation);

        if (Unit* unit = static_cast<Unit*>(this))
        {
            *data << unit->getSpeedRate(TYPE_WALK, true);
            *data << unit->getSpeedRate(TYPE_RUN, true);
            *data << unit->getSpeedRate(TYPE_RUN_BACK, true);
            *data << unit->getSpeedRate(TYPE_SWIM, true);
            *data << unit->getSpeedRate(TYPE_SWIM_BACK, true);
            *data << unit->getSpeedRate(TYPE_FLY, true);
            *data << unit->getSpeedRate(TYPE_FLY_BACK, true);
            *data << unit->getSpeedRate(TYPE_TURN_RATE, true);
        }
        else                                //\todo Zyres: this is ridiculous... only units have these types, but this function is a mess so don't breake anything.
        {
            *data << float(2.5f);
            *data << float(7.0f);
            *data << float(4.5f);
            *data << float(4.722222f);
            *data << float(2.5f);
            *data << float(7.0f);
            *data << float(4.5f);
            *data << float(3.141594f);
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ENABLED))   //VLack: On Mangos this is a nice spline movement code, but we never had such... Also, at this point we haven't got this flag, that's for sure, but fail just in case...
        {
            if (Unit* unit = static_cast<Unit*>(this))
                MovementMgr::PacketBuilder::WriteCreate(*unit->movespline, *data);
        }
    }
    else        // No UPDATEFLAG_LIVING
    {
        if (updateFlags & UPDATEFLAG_HAS_POSITION)  //0x40
        {
            if (updateFlags & UPDATEFLAG_TRANSPORT)
            {
                *data << float(GetTransOffsetX());
                *data << float(GetTransOffsetY());
                *data << float(GetTransOffsetZ());
                *data << float(GetTransOffsetO());
            }
            else
            {
                *data << float(m_position.x);
                *data << float(m_position.y);
                *data << float(m_position.z);
                *data << float(m_position.o);
            }
        }
    }

    if (updateFlags & UPDATEFLAG_LEGACY_GUID) // low guid
    {
        switch (getOType())
        {
        case TYPEID_OBJECT:
        case TYPEID_ITEM:
        case TYPEID_CONTAINER:
        case TYPEID_GAMEOBJECT:
        case TYPEID_DYNAMICOBJECT:
        case TYPEID_CORPSE:
            *data << uint32_t(GetNewGUID().getCounter());
            break;
        case TYPEID_UNIT:
            *data << uint32_t(0x0000000B);                // unk
            break;
        case TYPEID_PLAYER:
            if (updateFlags & UPDATEFLAG_SELF)
                *data << uint32_t(0x00000015);            // unk
            else
                *data << uint32_t(0x00000008);            // unk
            break;
        default:
            *data << uint32_t(0x00000000);                // unk
            break;
        }
    }

    if (updateFlags & UPDATEFLAG_LEGACY_GUID) // high guid
    {
        switch (getOType())
        {
        case TYPEID_OBJECT:
        case TYPEID_ITEM:
        case TYPEID_CONTAINER:
        case TYPEID_GAMEOBJECT:
        case TYPEID_DYNAMICOBJECT:
        case TYPEID_CORPSE:
            *data << uint32_t(static_cast<uint32_t>(GetNewGUID().getHighType())); // GetGUIDHigh()
            break;
        default:
            *data << uint32_t(0x00000000);                // unk
            break;
        }
    }

    if (updateFlags & UPDATEFLAG_HAS_TARGET)  //0x04
    {
        if (isCreatureOrPlayer())
            FastGUIDPack(*data, static_cast<Unit*>(this)->getTargetGuid()); //some compressed GUID
        else
            *data << uint64_t(0);
    }

    if (updateFlags & UPDATEFLAG_TRANSPORT)   //0x2
    {
        GameObject const* go = static_cast<GameObject*>(this);
        if (go && go->ToTransport())
            *data << uint32_t(go->getGOValue()->PathProgress);
        else
            *data << Util::getMSTime();
    }
}

void Object::buildMovementUpdateWotLK(ByteBuffer* data, uint16_t updateFlags, Player* /*target*/)
{
    *data << clientUpdateFlags(updateFlags, WoW::Expansion::_WotLK);

    if (updateFlags & UPDATEFLAG_LIVING)  //0x20
    {
        *data << toClientMovementFlags(obj_movement_info.getMovementFlags(), WoW::Expansion::_WotLK);

        *data << toClientMovementFlags2(obj_movement_info.getMovementFlags2(), WoW::Expansion::_WotLK);

        *data << Util::getMSTime();

        *data << float(m_position.x);
        *data << float(m_position.y);
        *data << float(m_position.z);
        *data << float(m_position.o);

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_TRANSPORT)) //0x0200
        {
            *data << WoWGuid(obj_movement_info.transport_guid);
            *data << float(GetTransOffsetX());
            *data << float(GetTransOffsetY());
            *data << float(GetTransOffsetZ());
            *data << float(GetTransOffsetO());
            *data << uint32_t(GetTransTime());
            *data << uint8_t(GetTransSeat());

            if (obj_movement_info.hasMovementFlag2(MOVEFLAG2_INTERPOLATED_MOVE))
                *data << uint32_t(obj_movement_info.transport_time2);
        }

        if (obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING)) || obj_movement_info.hasMovementFlag2(MOVEFLAG2_ALLOW_PITCHING))   // 0x2000000+0x0200000 flying/swimming, || sflags & SMOVE_FLAG_ENABLE_PITCH
        {
            *data << obj_movement_info.pitch_rate;
        }

        *data << obj_movement_info.fall_time;

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_FALLING))   // 0x00001000
        {

                *data << obj_movement_info.jump_info.velocity;
                *data << obj_movement_info.jump_info.sinAngle;
                *data << obj_movement_info.jump_info.cosAngle;
                *data << obj_movement_info.jump_info.xyspeed;
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ELEVATION))
            *data << float(obj_movement_info.spline_elevation);

        if (Unit* unit = static_cast<Unit*>(this))
        {
            *data << unit->getSpeedRate(TYPE_WALK, true);
            *data << unit->getSpeedRate(TYPE_RUN, true);
            *data << unit->getSpeedRate(TYPE_RUN_BACK, true);
            *data << unit->getSpeedRate(TYPE_SWIM, true);
            *data << unit->getSpeedRate(TYPE_SWIM_BACK, true);
            *data << unit->getSpeedRate(TYPE_FLY, true);
            *data << unit->getSpeedRate(TYPE_FLY_BACK, true);
            *data << unit->getSpeedRate(TYPE_TURN_RATE, true);
            *data << unit->getSpeedRate(TYPE_PITCH_RATE, true);
        }
        else                                //\todo Zyres: this is ridiculous... only units have these types, but this function is a mess so don't breake anything.
        {
            *data << float(2.5f);
            *data << float(7.0f);
            *data << float(4.5f);
            *data << float(4.722222f);
            *data << float(2.5f);
            *data << float(7.0f);
            *data << float(4.5f);
            *data << float(3.141594f);
            *data << float(3.14f);
        }

        if (obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ENABLED))   //VLack: On Mangos this is a nice spline movement code, but we never had such... Also, at this point we haven't got this flag, that's for sure, but fail just in case...
        {
            if (Unit* unit = static_cast<Unit*>(this))
                MovementMgr::PacketBuilder::WriteCreate(*unit->movespline, *data);
        }

    }
    else        // No UPDATEFLAG_LIVING
    {
        if (updateFlags & UPDATEFLAG_POSITION)        //0x0100
        {
            Transporter* transport = GetTransport();

            if (transport)
                *data << WoWGuid(transport->getGuid());
            else
                *data << uint8_t(0);

            *data << float(m_position.x);
            *data << float(m_position.y);
            *data << float(m_position.z);

            if (transport)
            {
                *data << float(GetTransOffsetX());
                *data << float(GetTransOffsetY());
                *data << float(GetTransOffsetZ());
            }
            else
            {
                *data << float(m_position.x);
                *data << float(m_position.y);
                *data << float(m_position.z);
            }

            *data << float(m_position.o);

            if (isCorpse())
                *data << float(m_position.o);   //VLack: repeat the orientation!
            else
                *data << float(0);
        }
        else if (updateFlags & UPDATEFLAG_HAS_POSITION)  //0x40
        {
            *data << float(m_position.x);
            *data << float(m_position.y);
            *data << float(m_position.z);
            *data << float(m_position.o);
        }
    }

    if (updateFlags & UPDATEFLAG_LEGACY_GUID)
    {
        switch (getOType())
        {
        case TYPEID_OBJECT:
        case TYPEID_ITEM:
        case TYPEID_CONTAINER:
        case TYPEID_GAMEOBJECT:
        case TYPEID_DYNAMICOBJECT:
        case TYPEID_CORPSE:
            *data << uint32_t(GetNewGUID().getCounter());
            break;
        case TYPEID_UNIT:
            *data << uint32_t(0x0000000B);                // unk
            break;
        case TYPEID_PLAYER:
            if (updateFlags & UPDATEFLAG_SELF)
                *data << uint32_t(0x0000002F);            // unk
            else
                *data << uint32_t(0x00000008);            // unk
            break;
        default:
            *data << uint32_t(0x00000000);                // unk
            break;
        }
    }

    if (updateFlags & UPDATEFLAG_HAS_TARGET)  //0x04
    {
        if (isCreatureOrPlayer())
            FastGUIDPack(*data, static_cast<Unit*>(this)->getTargetGuid()); //some compressed GUID
        else
            *data << uint64_t(0);
    }

    if (updateFlags & UPDATEFLAG_TRANSPORT)   //0x2
    {
        GameObject const* go = static_cast<GameObject*>(this);
        if (go && go->ToTransport())
            *data << uint32_t(go->getGOValue()->PathProgress);
        else
            *data << Util::getMSTime();
    }

    if (updateFlags & UPDATEFLAG_VEHICLE)
    {
        uint32_t vehicleid = 0;

        if (isCreature())
            vehicleid = static_cast<Creature*>(this)->GetCreatureProperties()->vehicleid;
        else
            if (isPlayer())
                vehicleid = static_cast<Player*>(this)->getMountVehicleId();

        *data << uint32_t(vehicleid);
        *data << float(GetTransOffsetO());
    }

    if (updateFlags & UPDATEFLAG_ROTATION)   //0x0200
    {
        if (isGameObject())
            *data << static_cast<GameObject*>(this)->getPackedLocalRotation();
    }
}

void Object::buildMovementUpdateCata(ByteBuffer* data, uint16_t updateFlags, Player* /*target*/)
{
    WoWGuid Guid = getGuid();
    uint32_t movementFlags = 0;
    uint16_t movementFlagsExtra = 0;

    bool hasTransportTime2 = false;
    bool hasVehicleId = false;
    bool hasFallDirection = false;
    bool hasFallData = false;
    bool hasPitch = false;
    bool hasSplineElevation = false;
    bool hasAIAnimKit = false;
    bool hasMovementAnimKit = false;
    bool hasMeleeAnimKit = false;

    uint32_t stopFrameCount = 0;

    data->writeBit(updateFlags & UPDATEFLAG_PLAY_HOVER_ANIM);
    data->writeBit(updateFlags & UPDATEFLAG_SUPPRESSED_GREETINGS);
    data->writeBit(updateFlags & UPDATEFLAG_ROTATION);
    data->writeBit(updateFlags & UPDATEFLAG_ANIM_KITS);
    data->writeBit(updateFlags & UPDATEFLAG_HAS_TARGET);
    data->writeBit(updateFlags & UPDATEFLAG_SELF);
    data->writeBit(updateFlags & UPDATEFLAG_VEHICLE);
    data->writeBit(updateFlags & UPDATEFLAG_LIVING);
    data->writeBits(stopFrameCount, 24);
    data->writeBit(updateFlags & UPDATEFLAG_NO_BIRTH_ANIM);
    data->writeBit(updateFlags & UPDATEFLAG_POSITION);          // UPDATEFLAG_GO_TRANSPORT_POSITION
    data->writeBit(updateFlags & UPDATEFLAG_HAS_POSITION);      // UPDATEFLAG_STATIONARY_POSITION
    data->writeBit(updateFlags & UPDATEFLAG_AREATRIGGER);
    data->writeBit(updateFlags & UPDATEFLAG_ENABLE_PORTALS);
    data->writeBit(updateFlags & UPDATEFLAG_TRANSPORT);

    if (updateFlags & UPDATEFLAG_LIVING)
    {
        Unit* unit = (Unit*)this;
        movementFlags = obj_movement_info.getMovementFlags();
        movementFlagsExtra = toClientMovementFlags2(obj_movement_info.getMovementFlags2(), WoW::Expansion::_Cata);

        hasTransportTime2 = !obj_movement_info.transport_guid.isEmpty() && obj_movement_info.transport_time2 != 0;
        hasVehicleId = unit->getVehicleKit() && unit->getVehicleKit()->getVehicleInfo();
        hasPitch = obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING)) || obj_movement_info.hasMovementFlag2(MOVEFLAG2_ALLOW_PITCHING);
        hasFallDirection = obj_movement_info.hasMovementFlag2(MOVEFLAG2_INTERPOLATED_TURN);
        hasFallData = hasFallDirection || obj_movement_info.fall_time != 0;
        hasSplineElevation = obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ELEVATION);

        data->writeBit(!movementFlags);
        data->writeBit(G3D::fuzzyEq(GetOrientation(), 0.0f));

        data->writeBit(Guid[7]);
        data->writeBit(Guid[3]);
        data->writeBit(Guid[2]);

        if (movementFlags)
            data->writeBits(movementFlags, 30);

        data->writeBit(unit->isSplineEnabled() && !isPlayer());
        data->writeBit(!hasPitch);
        data->writeBit(unit->isSplineEnabled());
        data->writeBit(hasFallData);
        data->writeBit(!hasSplineElevation);
        data->writeBit(Guid[5]);
        data->writeBit(!obj_movement_info.transport_guid.isEmpty());
        data->writeBit(0);

        if (!obj_movement_info.transport_guid.isEmpty())
        {
            WoWGuid tGuid = obj_movement_info.transport_guid;

            data->writeBit(tGuid[1]);
            data->writeBit(hasTransportTime2);
            data->writeBit(tGuid[4]);
            data->writeBit(tGuid[0]);
            data->writeBit(tGuid[6]);
            data->writeBit(hasVehicleId);
            data->writeBit(tGuid[7]);
            data->writeBit(tGuid[5]);
            data->writeBit(tGuid[3]);
            data->writeBit(tGuid[2]);
        }

        data->writeBit(Guid[4]);

        if (unit->isSplineEnabled())
            MovementMgr::PacketBuilder::WriteCreateBits(*unit->movespline, *data);

        data->writeBit(Guid[6]);

        if (hasFallData)
            data->writeBit(hasFallDirection);

        data->writeBit(Guid[0]);
        data->writeBit(Guid[1]);

        data->writeBit(0);
        data->writeBit(!movementFlagsExtra);

        if (movementFlagsExtra)
            data->writeBits(movementFlagsExtra, 12);
    }

    if (updateFlags & UPDATEFLAG_POSITION)
    {
        WoWGuid transGuid = obj_movement_info.transport_guid;

        data->writeBit(transGuid[5]);
        data->writeBit(hasVehicleId);
        data->writeBit(transGuid[0]);
        data->writeBit(transGuid[3]);
        data->writeBit(transGuid[6]);
        data->writeBit(transGuid[1]);
        data->writeBit(transGuid[4]);
        data->writeBit(transGuid[2]);
        data->writeBit(hasTransportTime2);
        data->writeBit(transGuid[7]);
    }

    if (updateFlags & UPDATEFLAG_HAS_TARGET)
    {
        if (isCreatureOrPlayer())
        {
            WoWGuid victimGuid = static_cast<Unit*>(this)->getTargetGuid();

            data->writeBit(victimGuid[2]);
            data->writeBit(victimGuid[7]);
            data->writeBit(victimGuid[0]);
            data->writeBit(victimGuid[4]);
            data->writeBit(victimGuid[5]);
            data->writeBit(victimGuid[6]);
            data->writeBit(victimGuid[1]);
            data->writeBit(victimGuid[3]);
        }
        else
            data->writeBits(0, 8);
    }

    if (updateFlags & UPDATEFLAG_ANIM_KITS)
    {
        data->writeBit(true);
        data->writeBit(true);
        data->writeBit(true);
    }

    data->flushBits();

    if (updateFlags & UPDATEFLAG_LIVING)
    {
        Unit* unit = (Unit*)this;

        data->writeByteSeq(Guid[4]);

        *data << unit->getSpeedRate(TYPE_RUN_BACK, true);

        if (hasFallData)
        {
            if (hasFallDirection)
            {
                *data << float(obj_movement_info.jump_info.xyspeed);
                *data << float(obj_movement_info.jump_info.sinAngle);
                *data << float(obj_movement_info.jump_info.cosAngle);
            }

            *data << uint32_t(obj_movement_info.fall_time);
            *data << float(obj_movement_info.jump_info.velocity);
        }

        *data << unit->getSpeedRate(TYPE_SWIM_BACK, true);

        if (hasSplineElevation)
            *data << float(obj_movement_info.spline_elevation);

        if (unit->isSplineEnabled())
        {
            MovementMgr::PacketBuilder::WriteCreateData(*unit->movespline, *data);
        }

        *data << float(unit->GetPositionZ());
        data->writeByteSeq(Guid[5]);

        if (obj_movement_info.transport_guid)
        {
            WoWGuid tGuid = obj_movement_info.transport_guid;

            data->writeByteSeq(tGuid[5]);
            data->writeByteSeq(tGuid[7]);

            *data << uint32_t(obj_movement_info.transport_time);
            *data << float(LocationVector::normalizeOrientation(GetTransOffsetO()));

            if (hasTransportTime2)
                *data << uint32_t(obj_movement_info.transport_time2);

            *data << float(GetTransOffsetY());
            *data << float(GetTransOffsetX());

            data->writeByteSeq(tGuid[3]);

            *data << float(GetTransOffsetZ());

            data->writeByteSeq(tGuid[0]);

            if (hasVehicleId)
                *data << uint32_t(unit->getVehicleKit()->getVehicleInfo()->ID);

            *data << int8_t(obj_movement_info.transport_seat);

            data->writeByteSeq(tGuid[1]);
            data->writeByteSeq(tGuid[6]);
            data->writeByteSeq(tGuid[2]);
            data->writeByteSeq(tGuid[4]);
        }

        *data << float(GetPositionX());
        *data << float(unit->getSpeedRate(TYPE_PITCH_RATE, true));

        data->writeByteSeq(Guid[3]);
        data->writeByteSeq(Guid[0]);

        *data << float(unit->getSpeedRate(TYPE_SWIM, true));
        *data << float(unit->GetPositionY());

        data->writeByteSeq(Guid[7]);
        data->writeByteSeq(Guid[1]);
        data->writeByteSeq(Guid[2]);

        *data << float(unit->getSpeedRate(TYPE_WALK, true));

        *data << uint32_t(Util::getMSTime());

        *data << float(unit->getSpeedRate(TYPE_TURN_RATE, true));

        data->writeByteSeq(Guid[6]);

        *data << float(unit->getSpeedRate(TYPE_FLY, true));

        if (!G3D::fuzzyEq(GetOrientation(), 0.0f))
            *data << float(LocationVector::normalizeOrientation(GetOrientation()));

        *data << unit->getSpeedRate(TYPE_RUN, true);

        *data << float(unit->getSpeedRate(TYPE_FLY_BACK, true));

        if (hasPitch)
            *data << static_cast<float>(obj_movement_info.pitch_rate);
    }

    if (updateFlags & UPDATEFLAG_VEHICLE)
    {
        uint32_t vehicleid = 0;

        if (isCreature())
        {
            vehicleid = static_cast<Creature*>(this)->GetCreatureProperties()->vehicleid;
        }
        else
        {
            if (isPlayer())
                vehicleid = static_cast<Player*>(this)->getMountVehicleId();
        }

        *data << float(LocationVector::normalizeOrientation(GetOrientation()));
        *data << uint32_t(vehicleid);
    }

    if (updateFlags & UPDATEFLAG_POSITION)
    {
        WoWGuid transGuid = obj_movement_info.transport_guid;

        data->writeByteSeq(transGuid[0]);
        data->writeByteSeq(transGuid[5]);

        if (hasVehicleId)
            *data << uint32_t(static_cast<Creature*>(this)->GetCreatureProperties()->vehicleid);

        data->writeByteSeq(transGuid[3]);

        *data << float(GetTransOffsetX());

        data->writeByteSeq(transGuid[4]);
        data->writeByteSeq(transGuid[6]);
        data->writeByteSeq(transGuid[1]);

        *data << uint32_t(obj_movement_info.transport_time);
        *data << float(GetTransOffsetY());

        data->writeByteSeq(transGuid[2]);
        data->writeByteSeq(transGuid[7]);

        *data << float(GetTransOffsetZ());
        *data << int8_t(obj_movement_info.transport_seat);
        *data << float(GetTransOffsetO());

        if (hasTransportTime2)
            *data << uint32_t(obj_movement_info.transport_time2);
    }

    if (updateFlags & UPDATEFLAG_ROTATION)
    {
        if (isGameObject())
            *data << int64_t(static_cast<GameObject*>(this)->getPackedLocalRotation());
    }

    if (updateFlags & UPDATEFLAG_AREATRIGGER)
    {
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << uint8_t(0);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
        *data << float(0.0f);
    }

    if (updateFlags & UPDATEFLAG_HAS_POSITION)
    {
        *data << float(LocationVector::normalizeOrientation(GetOrientation()));
        *data << float(GetPositionX());
        *data << float(GetPositionY());
        *data << float(GetPositionZ());
    }

    if (updateFlags & UPDATEFLAG_HAS_TARGET)
    {
        if (isCreatureOrPlayer())
        {
            WoWGuid victimGuid = static_cast<Unit*>(this)->getTargetGuid();

            data->writeByteSeq(victimGuid[4]);
            data->writeByteSeq(victimGuid[0]);
            data->writeByteSeq(victimGuid[3]);
            data->writeByteSeq(victimGuid[5]);
            data->writeByteSeq(victimGuid[7]);
            data->writeByteSeq(victimGuid[6]);
            data->writeByteSeq(victimGuid[2]);
            data->writeByteSeq(victimGuid[1]);
        }
        else
        {
            for (uint8_t i = 0; i < 8; ++i)
            {
                *data << uint8_t(0);
            }
        }
    }

    if (updateFlags & UPDATEFLAG_ANIM_KITS)
    {
        if (hasAIAnimKit)
            *data << uint16_t(0);
        if (hasMovementAnimKit)
            *data << uint16_t(0);
        if (hasMeleeAnimKit)
            *data << uint16_t(0);
    }

    if (updateFlags & UPDATEFLAG_TRANSPORT)
    {
        GameObject const* go = static_cast<GameObject*>(this);
        if (go && go->ToTransport())
            *data << uint32_t(go->getGOValue()->PathProgress);
        else
            *data << uint32_t(Util::getMSTime());
    }
}

void Object::buildMovementUpdateModern(ByteBuffer* data, uint16_t updateFlags, Player* target)
{
    // the block grew with every client from 6.x on
    const bool isWod = WoW::isServerExpansion(WoW::Expansion::_WoD);
    const bool atLeastBfA = WoW::isServerExpansionAtLeast(WoW::Expansion::_BfA);
    const bool atLeastShadowlands = WoW::isServerExpansionAtLeast(WoW::Expansion::_Shadowlands);
    const bool atLeastDragonflight = WoW::isServerExpansionAtLeast(WoW::Expansion::_Dragonflight);
    const bool atLeastTheWarWithin = WoW::isServerExpansionAtLeast(WoW::Expansion::_TheWarWithin);
    const bool atLeastMidnight = WoW::isServerExpansionAtLeast(WoW::Expansion::_Midnight);

    const uint32_t realmId = worldConfig.getGuidRealmId();
    const uint32_t mapId = target != nullptr ? target->GetMapId() : GetMapId();

    const bool living = (updateFlags & UPDATEFLAG_LIVING) != 0 && isCreatureOrPlayer();
    const bool transportPosition = (updateFlags & UPDATEFLAG_POSITION) != 0;
    const bool stationary = (updateFlags & UPDATEFLAG_HAS_POSITION) != 0;
    const bool hasTarget = (updateFlags & UPDATEFLAG_HAS_TARGET) != 0 && isCreatureOrPlayer();
    const bool serverTime = (updateFlags & UPDATEFLAG_TRANSPORT) != 0;
    const bool vehicle = (updateFlags & UPDATEFLAG_VEHICLE) != 0;
    const bool rotation = (updateFlags & UPDATEFLAG_ROTATION) != 0 && isGameObject();

    // 11.x: elevators and moving transports carry their progress in the game object block
    const GameObject* transportObject = atLeastTheWarWithin && isGameObject() ? static_cast<GameObject*>(this) : nullptr;
    const bool movingTransport = transportObject != nullptr && transportObject->getGoType() == GAMEOBJECT_TYPE_MO_TRANSPORT;
    const bool elevator = transportObject != nullptr && transportObject->getGoType() == GAMEOBJECT_TYPE_TRANSPORT;
    const bool gameObjectBlock = movingTransport || elevator;
    const std::vector<uint32_t> pauseTimes = elevator ? transportObject->getTransportStopFrames() : std::vector<uint32_t>();

    if (atLeastTheWarWithin)
        data->writeBit(!IsType(TYPE_ITEM));             // 11.x: the object has a position in the world
    data->writeBit(false);                              // no birth animation
    data->writeBit(false);                              // enable portals
    data->writeBit(false);                              // play hover animation
    if (isWod)
        data->writeBit(false);                          // suppresses greetings
    if (atLeastTheWarWithin)
        data->writeBit(updateFlags & UPDATEFLAG_SELF);  // 11.x: this is you, in front of the movement update
    data->writeBit(living);
    data->writeBit(transportPosition);
    data->writeBit(stationary);
    data->writeBit(hasTarget);
    data->writeBit(serverTime);
    data->writeBit(vehicle);
    data->writeBit(false);                              // anim kits
    data->writeBit(rotation);
    if (!atLeastTheWarWithin)
    {
        data->writeBit(false);                          // area trigger shape
        data->writeBit(false);                          // world effect of a gameobject
    }
    else
    {
        data->writeBit(gameObjectBlock);                // game object block: world effect, transport progress
    }

    if (isWod)
    {
        data->writeBit(updateFlags & UPDATEFLAG_SELF);
        data->writeBit(false);                          // replace active
        data->writeBit(false);                          // scene object
        data->writeBit(false);                          // pending scene instances
        data->flushBits();

        *data << uint32_t(0);                           // pause times of a transport
    }
    else
    {
        data->writeBit(false);                          // smooth phasing
        if (!atLeastTheWarWithin)
            data->writeBit(updateFlags & UPDATEFLAG_SELF);
        data->writeBit(false);                          // scene object
        if (atLeastBfA)
        {
            data->writeBit(updateFlags & UPDATEFLAG_SELF);  // active player
            data->writeBit(false);                      // conversation
            if (atLeastTheWarWithin)
            {
                data->writeBit(false);                  // 11.x: housing room
                data->writeBit(false);                  // housing decor
                data->writeBit(false);                  // mesh object
            }
        }
        else
        {
            data->writeBit(false);                      // rune state of the player
        }
        data->flushBits();
    }

    if (atLeastMidnight)
        *data << uint32_t(pauseTimes.size());           // 12.x: pause times of an elevator, the list closes the block

    if (living)
    {
        Unit* unit = static_cast<Unit*>(this);

        const uint32_t movementFlags = obj_movement_info.getMovementFlags();
        const uint32_t movementFlags2 = static_cast<uint32_t>(obj_movement_info.getMovementFlags2());
        const bool hasTransport = !obj_movement_info.transport_guid.isEmpty();
        const bool hasFallDirection = obj_movement_info.hasMovementFlag(MOVEFLAG_FALLING);
        const bool hasFall = hasFallDirection;

        *data << m_wowGuid.toGuid128(realmId, mapId);
        if (atLeastMidnight)
        {
            // 12.x: one 64 bit flag field
            *data << movementFlags64(movementFlags, static_cast<uint16_t>(movementFlags2));
        }
        else if (atLeastShadowlands)
        {
            // 9.x: the flags are plain fields behind the guid, the inertia bit closes the bit field
            *data << uint32_t(movementFlags);
            *data << uint32_t(movementFlags2);
            *data << uint32_t(0);                       // flags 3
        }
        *data << uint32_t(Util::getMSTime());
        *data << float(GetPositionX());
        *data << float(GetPositionY());
        *data << float(GetPositionZ());
        *data << float(LocationVector::normalizeOrientation(GetOrientation()));
        *data << float(obj_movement_info.getPitch());
        *data << float(obj_movement_info.getSplineElevation());
        *data << uint32_t(0);                           // removed movement forces
        *data << uint32_t(0);                           // move index
        if (atLeastMidnight)
            *data << float(1.0f);                       // 12.x: gravity modifier

        if (!atLeastShadowlands)
        {
            data->writeBits(movementFlags, 30);
            data->writeBits(movementFlags2, isWod ? 16 : 18);
        }
        if (atLeastDragonflight)
            data->writeBit(false);                      // standing on a game object
        data->writeBit(hasTransport);
        data->writeBit(hasFall);
        data->writeBit(false);                          // spline
        data->writeBit(false);                          // height change failed
        data->writeBit(false);                          // remote time valid
        if (atLeastShadowlands)
            data->writeBit(false);                      // inertia
        if (atLeastDragonflight)
            data->writeBit(false);                      // advanced flying
        if (atLeastTheWarWithin)
            data->writeBit(false);                      // 11.x: drive status
        data->flushBits();

        if (hasTransport)
            writeTransportInfo(*data, obj_movement_info, realmId, mapId);

        if (hasFall)
        {
            *data << uint32_t(obj_movement_info.fall_time);
            *data << float(obj_movement_info.jump_info.velocity);

            data->writeBit(hasFallDirection);
            data->flushBits();
            if (hasFallDirection)
            {
                *data << float(obj_movement_info.jump_info.sinAngle);
                *data << float(obj_movement_info.jump_info.cosAngle);
                *data << float(obj_movement_info.jump_info.xyspeed);
            }
        }

        *data << float(unit->getSpeedRate(TYPE_WALK, true));
        *data << float(unit->getSpeedRate(TYPE_RUN, true));
        *data << float(unit->getSpeedRate(TYPE_RUN_BACK, true));
        *data << float(unit->getSpeedRate(TYPE_SWIM, true));
        *data << float(unit->getSpeedRate(TYPE_SWIM_BACK, true));
        *data << float(unit->getSpeedRate(TYPE_FLY, true));
        *data << float(unit->getSpeedRate(TYPE_FLY_BACK, true));
        *data << float(unit->getSpeedRate(TYPE_TURN_RATE, true));
        *data << float(unit->getSpeedRate(TYPE_PITCH_RATE, true));

        *data << uint32_t(0);                           // movement forces
        if (atLeastBfA)
            *data << float(1.0f);                       // magnitude modifier of the movement forces
        if (atLeastDragonflight)
        {
            // 10.x: the advanced flying parameters of the mover
            *data << float(2.0f);                       // air friction
            *data << float(65.0f);                      // maximum velocity
            *data << float(1.0f);                       // lift coefficient
            *data << float(3.0f);                       // double jump velocity modifier
            *data << float(10.0f);                      // glide start minimum height
            *data << float(100.0f);                     // add impulse maximum speed
            *data << float(90.0f);                      // minimum banking rate
            *data << float(140.0f);                     // maximum banking rate
            *data << float(180.0f);                     // minimum pitching rate down
            *data << float(360.0f);                     // maximum pitching rate down
            *data << float(90.0f);                      // minimum pitching rate up
            *data << float(270.0f);                     // maximum pitching rate up
            *data << float(30.0f);                      // minimum turn velocity threshold
            *data << float(80.0f);                      // maximum turn velocity threshold
            *data << float(2.75f);                      // surface friction
            *data << float(7.0f);                       // over maximum deceleration
            *data << float(0.4f);                       // launch speed coefficient
        }
        // a unit on its way carries the spline, so the client keeps its pace and animation
        const bool hasSpline = unit->movespline->Initialized() && !unit->movespline->Finalized();
        data->writeBit(hasSpline);
        data->flushBits();
        if (hasSpline)
            MovementMgr::PacketBuilder::WriteCreateLegion(*unit->movespline, *data, unit, realmId);
    }

    if (isWod || atLeastMidnight)
    {
        // 6.x and 12.x: the position on the transport follows the living block, 7.x to 11.x send it last
        if (transportPosition)
            writeTransportInfo(*data, obj_movement_info, realmId, mapId);
    }
    else if (atLeastTheWarWithin)
    {
        *data << uint32_t(pauseTimes.size());           // pause times of an elevator, the list follows the rotation
    }
    else
    {
        *data << uint32_t(0);                           // pause times of a transport
    }

    if (stationary)
    {
        *data << float(GetPositionX());
        *data << float(GetPositionY());
        *data << float(GetPositionZ());
        *data << float(LocationVector::normalizeOrientation(GetOrientation()));
    }

    if (hasTarget)
        *data << WoWGuid(static_cast<Unit*>(this)->getTargetGuid()).toGuid128(realmId, mapId);

    if (serverTime)
    {
        // 11.x: always the server time, the transport progress goes through the game object block
        GameObject const* go = !atLeastTheWarWithin && isGameObject() ? static_cast<GameObject*>(this) : nullptr;
        if (go && go->ToTransport())
            *data << uint32_t(go->getGOValue()->PathProgress);
        else
            *data << uint32_t(Util::getMSTime());
    }

    if (vehicle)
    {
        uint32_t vehicleid = 0;
        if (isCreature())
            vehicleid = static_cast<Creature*>(this)->GetCreatureProperties()->vehicleid;
        else if (isPlayer())
            vehicleid = static_cast<Player*>(this)->getMountVehicleId();

        *data << uint32_t(vehicleid);
        *data << float(GetOrientation());
    }

    if (rotation)
        *data << uint64_t(static_cast<GameObject*>(this)->getPackedLocalRotation());

    if (atLeastTheWarWithin && !atLeastMidnight)
    {
        for (const uint32_t pauseTime : pauseTimes)
            *data << pauseTime;
    }

    if (!isWod && !atLeastMidnight)
    {
        if (transportPosition)
            writeTransportInfo(*data, obj_movement_info, realmId, mapId);
    }

    // 11.x: world effect, then the time offset of a moving transport or the path progress of an elevator
    if (gameObjectBlock)
    {
        const uint32_t period = transportObject->getTransportPeriod();

        *data << uint32_t(0);                           // world effect
        data->writeBit(false);                          // unused value follows
        data->writeBit(movingTransport);
        data->writeBit(!movingTransport);               // has path progress
        data->flushBits();

        if (movingTransport)
        {
            // position in the period relative to the server time
            uint32_t timeOffset = 0;
            if (period != 0)
            {
                const int64_t offset = (int64_t(transportObject->getGOValue()->PathProgress) - int64_t(Util::getMSTime())) % int64_t(period);
                timeOffset = static_cast<uint32_t>((offset + int64_t(period)) % int64_t(period));
            }
            *data << uint32_t(timeOffset);
            *data << uint32_t(0);                       // next stop timestamp
            data->writeBit(false);                      // has next stop
            data->writeBit(false);                      // stopped
            data->writeBit(false);
            data->flushBits();
        }
        else
        {
            *data << float(period != 0 ? float(transportObject->getGOValue()->PathProgress) / float(period) : 0.0f);
        }
    }

    // 8.x+: the active player block announced in the header: scene instances and the rune state of death knights
    if (atLeastBfA && (updateFlags & UPDATEFLAG_SELF))
    {
        constexpr uint32_t maxRunes = 6;
        const bool hasRuneState = isPlayer() && static_cast<Player*>(this)->getClass() == DEATHKNIGHT;

        data->writeBit(false);                          // scene instance ids
        data->writeBit(hasRuneState);
        data->flushBits();

        if (hasRuneState)
        {
            *data << uint8_t((1 << maxRunes) - 1);       // rune mask
            *data << uint8_t((1 << maxRunes) - 1);       // ready runes
            *data << uint32_t(maxRunes);
            for (uint32_t i = 0; i < maxRunes; ++i)
                *data << uint8_t(255);                   // remaining cooldown, 255 = ready
        }
    }

    if (atLeastMidnight)
    {
        for (const uint32_t pauseTime : pauseTimes)
            *data << pauseTime;
    }
}

void Object::buildMovementUpdateMop(ByteBuffer* data, uint16_t updateFlags, Player* /*target*/)
{
    WoWGuid Guid = getGuid();

    data->writeBit(false);
    data->writeBit(false); // hasAnimKits
    data->writeBit(updateFlags & UPDATEFLAG_LIVING); // hasLiving
    data->writeBit(false);
    data->writeBit(false);
    data->writeBits(0, 22);
    data->writeBit(updateFlags & UPDATEFLAG_VEHICLE); // hasVehicle
    data->writeBit(false);
    data->writeBit(false);
    data->writeBit(updateFlags & UPDATEFLAG_TRANSPORT); // hasTransport
    data->writeBit(updateFlags & UPDATEFLAG_ROTATION); // hasGobjectRotation
    data->writeBit(false);
    data->writeBit(updateFlags & UPDATEFLAG_SELF); // self
    data->writeBit(updateFlags & UPDATEFLAG_HAS_TARGET); // hasTarget
    data->writeBit(false);
    data->writeBit(false);
    data->writeBit(false);
    data->writeBit(false); // hasAreaTriggerData (player: false)
    data->writeBit(updateFlags & UPDATEFLAG_POSITION); // hasTransportPosition (GO)
    data->writeBit(false);
    data->writeBit(updateFlags & UPDATEFLAG_HAS_POSITION); // hasStacionaryPostion

    bool hasTransport = false;
    bool isSplineEnabled = false;
    bool hasPitch = false;
    bool hasFallData = false;
    bool hasFallDirection = false;
    bool hasElevation = false;
    [[maybe_unused]] bool hasOrientation = !IsType(TYPE_ITEM);
    bool hasTimeStamp = false;
    bool hasTransportTime2 = false;
    bool hasTransportTime3 = false;
    uint32_t movementFlags = obj_movement_info.getMovementFlags();
    uint32_t movementFlags2 = static_cast<uint32_t>(obj_movement_info.getMovementFlags2());

    if (IsType(TYPE_UNIT))
    {
        hasTransport = !obj_movement_info.transport_guid.isEmpty();
        isSplineEnabled = false; // unit->IsSplineEnabled();

        if (getObjectTypeId() == TYPEID_PLAYER)
        {
            hasPitch = obj_movement_info.getMovementStatusInfo().hasPitch;
            hasFallData = obj_movement_info.getMovementStatusInfo().hasFallData;
            hasFallDirection = obj_movement_info.getMovementStatusInfo().hasFallDirection;
            hasElevation = obj_movement_info.getMovementStatusInfo().hasSplineElevation;
            hasTransportTime2 = hasTransport && obj_movement_info.getMovementStatusInfo().hasTransportTime2;
            hasTransportTime3 = hasTransport && obj_movement_info.getMovementStatusInfo().hasTransportTime3;
        }
        else
        {
            hasPitch = obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING)) ||
                obj_movement_info.hasMovementFlag2(MOVEFLAG2_ALLOW_PITCHING);
            hasFallData = obj_movement_info.hasMovementFlag2(MOVEFLAG2_INTERPOLATED_TURN);
            hasFallDirection = obj_movement_info.hasMovementFlag(MOVEFLAG_FALLING);
            hasElevation = obj_movement_info.hasMovementFlag(MOVEFLAG_SPLINE_ELEVATION);
        }
        hasTimeStamp = (obj_movement_info.update_time != 0);
    }

    if (updateFlags & UPDATEFLAG_LIVING)
    {
        Unit* unit = (Unit*)this;

        data->writeBit(Guid[2]);
        data->writeBit(false);
        data->writeBit(!hasPitch);
        data->writeBit(hasTransport);
        data->writeBit(false);

        if (hasTransport)
        {
            WoWGuid tGuid = obj_movement_info.transport_guid;

            data->writeBit(tGuid[4]);
            data->writeBit(tGuid[2]);
            data->writeBit(hasTransportTime3);
            data->writeBit(tGuid[0]);
            data->writeBit(tGuid[1]);
            data->writeBit(tGuid[3]);
            data->writeBit(tGuid[6]);
            data->writeBit(tGuid[7]);
            data->writeBit(hasTransportTime2);
            data->writeBit(tGuid[5]);
        }

        data->writeBit(!hasTimeStamp);
        data->writeBit(Guid[6]);
        data->writeBit(Guid[4]);
        data->writeBit(Guid[3]);

        data->writeBit(G3D::fuzzyEq(GetOrientation(), 0.0f));

        data->writeBit(true); // movement counter
        data->writeBit(Guid[5]);
        data->writeBits(0, 22);

        data->writeBit(!movementFlags);
        data->writeBits(0, 19);
        data->writeBit(hasFallData);

        if (movementFlags)
            data->writeBits(movementFlags, 30);

        data->writeBit(!hasElevation);
        data->writeBit(isSplineEnabled);
        data->writeBit(false);
        data->writeBit(Guid[0]);
        data->writeBit(Guid[7]);
        data->writeBit(Guid[1]);

        if (isSplineEnabled)
        {
            MovementMgr::PacketBuilder::WriteCreateBits(*unit->movespline, *data);
        }

        data->writeBit(!movementFlags2);

        if (hasFallData)
            data->writeBit(hasFallDirection);

        if (movementFlags2)
            data->writeBits(movementFlags2, 13);
    }

    if (updateFlags & UPDATEFLAG_POSITION)
    {
        WoWGuid transGuid = obj_movement_info.transport_guid;

        data->writeBit(transGuid[4]);
        data->writeBit(transGuid[1]);
        data->writeBit(transGuid[0]);
        data->writeBit(hasTransportTime2);
        data->writeBit(transGuid[6]);
        data->writeBit(transGuid[5]);
        data->writeBit(transGuid[3]);
        data->writeBit(transGuid[2]);
        data->writeBit(transGuid[7]);
        data->writeBit(hasTransportTime3);
    }

    if (updateFlags & UPDATEFLAG_HAS_TARGET)
    {
        WoWGuid victimGuid = static_cast<Unit*>(this)->getTargetGuid();

        data->writeBit(victimGuid[4]);
        data->writeBit(victimGuid[6]);
        data->writeBit(victimGuid[5]);
        data->writeBit(victimGuid[2]);
        data->writeBit(victimGuid[0]);
        data->writeBit(victimGuid[1]);
        data->writeBit(victimGuid[3]);
        data->writeBit(victimGuid[7]);
    }

    data->flushBits();

    if (updateFlags & UPDATEFLAG_LIVING)
    {
        Unit* unit = (Unit*)this;
        ;
        if (hasTransport)
        {
            WoWGuid tGuid = obj_movement_info.transport_guid;

            data->writeByteSeq(tGuid[7]);
            *data << float(GetTransOffsetX());

            if (hasTransportTime3)
                *data << uint32_t(obj_movement_info.fall_time);

            *data << float(GetTransOffsetO());
            *data << float(GetTransOffsetY());
            data->writeByteSeq(tGuid[4]);
            data->writeByteSeq(tGuid[1]);
            data->writeByteSeq(tGuid[3]);
            *data << float(GetTransOffsetZ());
            data->writeByteSeq(tGuid[5]);

            if (hasTransportTime2)
                *data << uint32_t(obj_movement_info.transport_time2);

            data->writeByteSeq(tGuid[0]);
            *data << int8_t(obj_movement_info.transport_seat);
            data->writeByteSeq(tGuid[6]);
            data->writeByteSeq(tGuid[2]);
            *data << uint32_t(obj_movement_info.transport_time);
        }

        data->writeByteSeq(Guid[4]);

        if (isSplineEnabled)
        {
            MovementMgr::PacketBuilder::WriteCreateData(*unit->movespline, *data);
        }

        *data << float(unit->getSpeedRate(TYPE_FLY, true));

        data->writeByteSeq(Guid[2]);

        if (hasFallData)
        {
            if (hasFallDirection)
            {
                *data << float(obj_movement_info.jump_info.xyspeed);
                *data << float(obj_movement_info.jump_info.cosAngle);
                *data << float(obj_movement_info.jump_info.sinAngle);
            }

            *data << uint32_t(obj_movement_info.fall_time);
            *data << float(obj_movement_info.jump_info.velocity);
        }

        data->writeByteSeq(Guid[1]);
        *data << float(unit->getSpeedRate(TYPE_TURN_RATE, true));

        if (hasTimeStamp)
            *data << static_cast<uint32_t>(obj_movement_info.update_time);

        *data << float(unit->getSpeedRate(TYPE_RUN_BACK, true));

        if (hasElevation)
            *data << float(obj_movement_info.spline_elevation);

        data->writeByteSeq(Guid[7]);
        *data << float(unit->getSpeedRate(TYPE_PITCH_RATE, true));
        *data << float(GetPositionX());

        if (hasPitch)
            *data << float(obj_movement_info.getPitch());

        if (!G3D::fuzzyEq(GetOrientation(), 0.0f))
            *data << float(LocationVector::normalizeOrientation(GetOrientation()));

        *data << float(unit->getSpeedRate(TYPE_WALK, true));
        *data << float(GetPositionY());
        *data << float(unit->getSpeedRate(TYPE_FLY_BACK, true));
        data->writeByteSeq(Guid[3]);
        data->writeByteSeq(Guid[5]);
        data->writeByteSeq(Guid[6]);
        data->writeByteSeq(Guid[0]);
        *data << float(unit->getSpeedRate(TYPE_SWIM_BACK, true));
        *data << float(unit->getSpeedRate(TYPE_RUN, true));
        *data << float(unit->getSpeedRate(TYPE_SWIM, true));
        *data << float(GetPositionZ());
    }

    if (updateFlags & UPDATEFLAG_POSITION)
    {
        WoWGuid transGuid = obj_movement_info.transport_guid;

        if (hasTransportTime2)
            *data << obj_movement_info.transport_time2;

        *data << float(GetTransOffsetY());
        *data << int8_t(GetTransSeat());
        *data << float(GetTransOffsetX());
        data->writeByteSeq(transGuid[2]);
        data->writeByteSeq(transGuid[4]);
        data->writeByteSeq(transGuid[1]);

        if (hasTransportTime3)
            *data << obj_movement_info.transport_time3;

        *data << uint32_t(GetTransTime());

        *data << float(GetTransOffsetO());
        *data << float(GetTransOffsetZ());

        data->writeByteSeq(transGuid[6]);
        data->writeByteSeq(transGuid[0]);
        data->writeByteSeq(transGuid[5]);
        data->writeByteSeq(transGuid[3]);
        data->writeByteSeq(transGuid[7]);
    }

    if (updateFlags & UPDATEFLAG_HAS_TARGET)
    {
        WoWGuid victimGuid = static_cast<Unit*>(this)->getTargetGuid();

        data->writeByteSeq(victimGuid[7]);
        data->writeByteSeq(victimGuid[1]);
        data->writeByteSeq(victimGuid[5]);
        data->writeByteSeq(victimGuid[2]);
        data->writeByteSeq(victimGuid[6]);
        data->writeByteSeq(victimGuid[3]);
        data->writeByteSeq(victimGuid[0]);
        data->writeByteSeq(victimGuid[4]);
    }

    if (updateFlags & UPDATEFLAG_VEHICLE)
    {
        uint32_t vehicleid = 0;

        if (isCreature())
        {
            vehicleid = static_cast<Creature*>(this)->GetCreatureProperties()->vehicleid;
        }
        else
        {
            if (isPlayer())
                vehicleid = static_cast<Player*>(this)->getMountVehicleId();
        }

        *data << uint32_t(vehicleid);
        *data << float(GetOrientation());
    }

    if (updateFlags & UPDATEFLAG_HAS_POSITION)
    {
        *data << float(GetPositionY());
        *data << float(GetPositionZ());
        *data << float(LocationVector::normalizeOrientation(GetOrientation()));
        *data << float(GetPositionX());
    }

    if (updateFlags & UPDATEFLAG_TRANSPORT)
    {
        // static_cast<Transporter*> unconditionally "succeeds" (it never checks the
        // runtime type), so this used to read garbage through a mismatched vtable for
        // any transport-flagged object that isn't actually a GAMEOBJECT_TYPE_MO_TRANSPORT
        // instance (e.g. a GAMEOBJECT_TYPE_TRANSPORT elevator). It also called
        // getAnimationProgress(), an unrelated 0-255 byte field, not the millisecond-scale
        // PathProgress the client needs to track the transport's actual path timing -
        // this desync is what let a transport move without properly carrying its riders.
        GameObject const* go = static_cast<GameObject*>(this);
        if (go && go->ToTransport())
            *data << uint32_t(go->getGOValue()->PathProgress);
        else
            *data << uint32_t(Util::getMSTime());
    }

    if (updateFlags & UPDATEFLAG_ROTATION)
    {
        if (isGameObject())
            *data << uint64_t(static_cast<GameObject*>(this)->getPackedLocalRotation());
    }
}

namespace
{
    // 1.x numbers the roles of an npc in its own way, a client of 1.x takes a vendor of 2.x for an innkeeper
    uint32_t toClassicNpcFlags(uint32_t npcFlags)
    {
        struct NpcRole
        {
            uint32_t serverFlags;
            uint32_t clientFlag;
        };

        static constexpr uint32_t trainer = UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_CLASS | UNIT_NPC_FLAG_TRAINER_PROFESSION;
        static constexpr uint32_t vendor = UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_VENDOR_AMMO | UNIT_NPC_FLAG_VENDOR_FOOD |
            UNIT_NPC_FLAG_VENDOR_POISON | UNIT_NPC_FLAG_VENDOR_REAGENT;

        static constexpr NpcRole roles[] =
        {
            { UNIT_NPC_FLAG_GOSSIP,         0x0001 },
            { UNIT_NPC_FLAG_QUESTGIVER,     0x0002 },
            { vendor,                       0x0004 },
            { UNIT_NPC_FLAG_TAXI,           0x0008 },
            { trainer,                      0x0010 },
            { UNIT_NPC_FLAG_SPIRITHEALER,   0x0020 },
            { UNIT_NPC_FLAG_SPIRITGUIDE,    0x0040 },
            { UNIT_NPC_FLAG_INNKEEPER,      0x0080 },
            { UNIT_NPC_FLAG_BANKER,         0x0100 },
            { UNIT_NPC_FLAG_CHARTERGIVER,   0x0200 },
            { UNIT_NPC_FLAG_TABARDDESIGNER, 0x0400 },
            { UNIT_NPC_FLAG_BATTLEMASTER,   0x0800 },
            { UNIT_NPC_FLAG_AUCTIONEER,     0x1000 },
            { UNIT_NPC_FLAG_STABLEMASTER,   0x2000 },
            { UNIT_NPC_FLAG_ARMORER,        0x4000 }
        };

        uint32_t clientFlags = 0;
        for (const auto& role : roles)
        {
            if (npcFlags & role.serverFlags)
                clientFlags |= role.clientFlag;
        }

        return clientFlags;
    }
}

void Object::buildValuesUpdate(uint8_t updateType, ByteBuffer* data, UpdateMask* updateMask, Player* target)
{
    if (updateMask == nullptr)
    {
        sLogger.failure("Object::buildValuesUpdate invalid updateMask (nullptr)");
        return;
    }

    const bool isCreate = (updateType == UPDATETYPE_CREATE_OBJECT || updateType == UPDATETYPE_CREATE_OBJECT2);

    if (isGameObject() && !isTransporter())
    {
        updateMask->SetBit(Version::gameObjectDynamicFlagsIndex());

        if (!isCreate)
        {
            if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                updateMask->SetBit(Version::layouts().gameObject.index(GameObjectField::AnimationProgress));
            else if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
                updateMask->SetBit(Version::layouts().gameObject.index(GameObjectField::Bytes1AnimationProgress));
            else
                updateMask->SetBit(Version::layouts().gameObject.index(GameObjectField::Bytes2AnimationProgress));
        }
    }

    if (updateMask->GetCount() != m_valuesCount)
    {
        sLogger.failure("Object::buildValuesUpdate values count in update mask is not equal to object values count!");
        return;
    }

    // 6.x+ guid fields: the 64 bit guid of the server becomes the 128 bit guid of the client, four values per field
    std::unordered_map<uint32_t, uint32_t> guidValues;
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
    {
        const uint32_t realmId = worldConfig.getGuidRealmId();
        const uint32_t mapId = target != nullptr ? target->GetMapId() : GetMapId();

        for (const uint16_t index : guidValueIndexes(m_objectTypeId))
        {
            if (index + 3u >= m_valuesCount)
                continue;

            if (!updateMask->GetBit(index) && !updateMask->GetBit(index + 1u))
                continue;

            uint64_t rawGuid = 0;
            std::memcpy(&rawGuid, &m_uint32Values[index], sizeof(rawGuid));

            const WoWGuid128 guid = WoWGuid(rawGuid).toGuid128(realmId, mapId);
            const uint32_t words[4] =
            {
                static_cast<uint32_t>(guid.low), static_cast<uint32_t>(guid.low >> 32),
                static_cast<uint32_t>(guid.high), static_cast<uint32_t>(guid.high >> 32)
            };

            for (uint32_t part = 0; part < 4; ++part)
            {
                // a create block only carries the values that are set
                if (isCreate && words[part] == 0)
                    updateMask->UnsetBit(index + part);
                else
                    updateMask->SetBit(index + part);

                guidValues[index + part] = words[part];
            }
        }
    }

    uint32_t block_count = 0;
    uint32_t values_count = 0;

    if (m_valuesCount > 2 * 0x20 && !isCreate)
    {
        block_count = updateMask->GetUpdateBlockCount();
        values_count = std::min<uint32_t>(block_count * 0x20, m_valuesCount);
    }
    else
    {
        block_count = updateMask->GetBlockCount();
        values_count = m_valuesCount;
    }

    *data << uint8_t(block_count);
    data->append(updateMask->GetMask(), block_count * 4);

    // Resolve type pointers and field indices once outside the hot loop
    auto* const creature = (target != nullptr && isCreature()) ? dynamic_cast<Creature*>(this) : nullptr;
    auto* const gameobject = (target != nullptr && isGameObject()) ? static_cast<GameObject*>(this) : nullptr;
    auto* const corpse = (target != nullptr && isCorpse()) ? static_cast<Corpse*>(this) : nullptr;

    const uint32_t unitFlagsIdx = creature ? Version::layouts().unit.index(UnitField::UnitFlags) : 0;
    const uint32_t displayIdIdx = creature ? Version::layouts().unit.index(UnitField::DisplayId) : 0;
    const uint32_t unitDynFlagsIdx = creature ? Version::unitDynamicFlagsIndex() : 0;
    const uint32_t goDynFlagsIdx = gameobject ? Version::gameObjectDynamicFlagsIndex() : 0;
    const uint32_t corpseDynFlagsIdx = corpse ? Version::layouts().corpse.index(CorpseField::DynamicFlags) : 0;
    const bool isMopOrNewer = WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop);
    const bool hasClassicNpcFlags = isCreature() && WoW::isServerExpansion(WoW::Expansion::_Vanilla);
    const uint32_t npcFlagsIdx = hasClassicNpcFlags ? Version::layouts().unit.index(UnitField::NpcFlags) : 0;

    for (uint32_t idx = 0; idx < values_count; ++idx)
    {
        if (!updateMask->GetBit(idx))
            continue;

        // Some data must be altered because it has to be different to each player
        auto bitValue = m_uint32Values[idx];

        if (const auto guidValue = guidValues.find(idx); guidValue != guidValues.end())
            bitValue = guidValue->second;

        if (hasClassicNpcFlags && idx == npcFlagsIdx)
            bitValue = toClassicNpcFlags(bitValue);

        if (creature != nullptr)
        {
            if (idx == unitFlagsIdx)
            {
                // Remove not selectable flag if GM mode is activated
                if (target->isGMFlagSet())
                    bitValue &= ~UNIT_FLAG_NOT_SELECTABLE;
            }
            else if (idx == displayIdIdx)
            {
                // Trigger npcs
                if (creature->GetCreatureProperties()->isTriggerNpc && target->isGMFlagSet())
                {
                    bitValue = creature->GetCreatureProperties()->getVisibleModelForTriggerNpc();
                }
            }
            else if (idx == unitDynFlagsIdx)
            {
                // On Mop, U_DYN_FLAG_LOOTABLE is a persistent flag (set once on
                // Creature::die() when the kill produced loot, cleared once by the
                // loot-release handler once everything is taken - see Creature::die()
                // and handleLootReleaseOpcode in LootHandler.cpp) instead of something
                // re-derived on every broadcast. Stripping and re-adding it here from
                // HasLootForPlayer()/loot.isLooted() fights that persistent state: as
                // soon as one recompute call finds no unlooted content left for THIS
                // viewer (e.g. gold already collected by another group member), it wipes
                // the bit for every viewer and the Mop client falls back to attacking the
                // corpse instead of looting it. Only the tag/tap bits are viewer-relative
                // and need recomputing here.
                const uint32_t clearMask = isMopOrNewer
                                               ? (U_DYN_FLAG_TAGGED_BY_OTHER | U_DYN_FLAG_TAPPED_BY_PLAYER)
                                               : (U_DYN_FLAG_LOOTABLE | U_DYN_FLAG_TAGGED_BY_OTHER | U_DYN_FLAG_TAPPED_BY_PLAYER);

                auto dynamicFlags = bitValue & ~clearMask;

                // Tagging
                if (creature->getTaggerGuid())
                {
                    dynamicFlags |= U_DYN_FLAG_TAGGED_BY_OTHER;

                    if (creature->isTaggedByPlayerOrItsGroup(target))
                        dynamicFlags |= U_DYN_FLAG_TAPPED_BY_PLAYER;
                }

                if (!isMopOrNewer && !creature->loot.isLooted() && creature->HasLootForPlayer(target))
                    dynamicFlags |= U_DYN_FLAG_LOOTABLE;

                bitValue = dynamicFlags;
            }
        }
        else if (gameobject != nullptr)
        {
            if (idx == goDynFlagsIdx)
            {
                union
                {
                    struct
                    {
                        uint16_t dynamicFlags;
                        int16_t pathProgress;
                    } field_parts;

                    uint32_t dynamicField;
                };

                dynamicField = bitValue;
                field_parts.dynamicFlags &= ~(GO_DYN_FLAG_INTERACTABLE | GO_DYN_FLAG_SPARKLE);

                // isTransporter() is only true for the full Transporter class
                // (GAMEOBJECT_TYPE_MO_TRANSPORT, e.g. zeppelins/boats) - it does not
                // recognize legacy GAMEOBJECT_TYPE_TRANSPORT elevators
                // (GameObject_Transport), so this used to silently zero out the path
                // progress this class of object was relying on to sync movement to
                // clients. Checking the object type directly covers both.
                const bool isMovingTransport = gameobject->getGoType() == GAMEOBJECT_TYPE_TRANSPORT || gameobject->getGoType() == GAMEOBJECT_TYPE_MO_TRANSPORT;
                // 5.x: -1 leaves the animation to the state of the object
                if (!isMovingTransport)
                    field_parts.pathProgress = WoW::isServerExpansion(WoW::Expansion::_Mop) ? int16_t(-1) : int16_t(0);

                const auto gobProperties = gameobject->GetGameObjectProperties();

                // Loot
                if (!gobProperties->goMap.empty() || !gobProperties->itemMap.empty())
                {
                    auto activeObject = false;
                    for (const auto& questPair : gobProperties->goMap)
                    {
                        if (auto* const questLog = target->getQuestLogByQuestId(questPair.first->id))
                        {
                            const auto quest = questLog->getQuestProperties();
                            if (quest->count_required_mob == 0)
                                continue;

                            for (uint8_t i = 0; i < 4; ++i)
                            {
                                if (quest->required_mob_or_go[i] == static_cast<int32_t>(gameobject->getEntry()))
                                {
                                    if (questLog->getMobCountByIndex(i) < quest->required_mob_or_go_count[i])
                                    {
                                        activeObject = true;
                                        break;
                                    }
                                }
                            }
                        }

                        if (activeObject)
                            break;
                    }

                    if (!activeObject)
                    {
                        for (const auto& questItemData : gobProperties->itemMap)
                        {
                            for (const auto& itemPair : questItemData.second)
                            {
                                auto* const questLog = target->getQuestLogByQuestId(questItemData.first->id);
                                if (questLog == nullptr)
                                    continue;

                                if (target->getItemInterface()->GetItemCount(itemPair.first) < itemPair.second)
                                {
                                    activeObject = true;
                                    break;
                                }
                            }

                            if (activeObject)
                                break;
                        }
                    }

                    if (activeObject)
                        field_parts.dynamicFlags |= GO_DYN_FLAG_INTERACTABLE | GO_DYN_FLAG_SPARKLE;
                }

                // Interactable gameobject
                if (!(field_parts.dynamicFlags & GO_DYN_FLAG_INTERACTABLE))
                {
                    if (gameobject->isQuestGiver())
                    {
                        auto* const objectQuestGiver = dynamic_cast<GameObject_QuestGiver*>(this);
                        if (objectQuestGiver->HasQuests())
                        {
                            auto activeObject = false;
                            for (const auto& questRelation : objectQuestGiver->getQuestList())
                            {
                                if (questRelation == nullptr)
                                    continue;

                                const auto questProperties = questRelation->qst;
                                if (questProperties == nullptr)
                                    continue;

                                // Activate object if player has not started the quest but only if player is also able to start quest
                                // or if player has the quest and object is the quest ender
                                if ((questRelation->type & QUESTGIVER_QUEST_START && !target->hasQuestInQuestLog(questProperties->id)
                                        && sQuestMgr.CalcQuestStatus(gameobject, target, questRelation.get()) >= QuestStatus::AvailableChat) ||
                                    (questRelation->type & QUESTGIVER_QUEST_END && target->hasQuestInQuestLog(questProperties->id)))
                                {
                                    activeObject = true;
                                    break;
                                }
                            }

                            if (activeObject)
                                field_parts.dynamicFlags |= GO_DYN_FLAG_INTERACTABLE;
                        }
                    }
                }

                bitValue = dynamicField;
            }
        }
        else if (corpse != nullptr)
        {
            if (idx == corpseDynFlagsIdx)
            {
                auto dynamicFlags = bitValue & ~(U_DYN_FLAG_LOOTABLE | U_DYN_FLAG_TAPPED_BY_PLAYER);

                // Loot
                // TODO: missing check if player is eligible to loot this corpse
                if (!corpse->loot.isLooted())
                    dynamicFlags |= U_DYN_FLAG_LOOTABLE | U_DYN_FLAG_TAPPED_BY_PLAYER;

                bitValue = dynamicFlags;
            }
        }

        *data << bitValue;
    }

    // 5.x to 7.x close the block with the dynamic values, a single 0 in 5.x
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
        writeEmptyDynamicValues(*data, m_objectTypeId);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        *data << static_cast<uint8_t>(0);
}

// MIT End

bool Object::SetPosition(const LocationVector& v, bool allowPorting /* = false */)
{
    const bool updateMap = isCreatureOrPlayer()
                               ? !m_position.isSameTransform(v)
                               : !m_position.isSame2D(v);

    m_position = v;

    bool result = true;

    // Pre-Cataclysm maps had no playable terrain below Z = -500 (unlike Vashj'ir/Deepholm in 4.x+)
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && !allowPorting && v.z < -500.0f)
    {
        m_position.z = 500.0f;
        sLogger.failure("setPosition: fell through map; height ported");
        result = false;
    }

    if (IsInWorld() && updateMap)
    {
        m_WorldMap->onObjectMoved(this);
    }

    updatePositionData();

    return result;
}

bool Object::SetPosition(float newX, float newY, float newZ, float newOrientation, bool allowPorting)
{
    if (!isValidMapCoord(newX, newY, newZ, newOrientation))
        return false;

    if (std::isnan(newX) || std::isnan(newY) || std::isnan(newZ) || std::isnan(newOrientation))
    {
        sLogger.failure("Object::SetPosition one of the position values is NaN, returning false!");
        return false;
    }

    bool updateMap = false;
    bool result = true;

    // It's a good idea to push through EVERY transport position change, no matter how small they are. By: VLack aka. VLsoft
    if (auto* gameObject = ToGameObject(); gameObject != nullptr && gameObject->GetGameObjectProperties()->type == GAMEOBJECT_TYPE_MO_TRANSPORT)
        updateMap = true;

    Unit* const unit = ToUnit();
    const LocationVector newPos{newX, newY, newZ, newOrientation};
    const bool unitTransformChanged = unit != nullptr && !m_position.isSameTransform(newPos);

    // Units are the source of combat/stealth awareness events. Keep their
    // SpatialIndex position current for every accepted relocation so crossing
    // an aggro/LOS boundary cannot be hidden behind the legacy 2-yard throttle.
    // VisibilitySystem::onObjectMoved() performs its own interest throttling,
    // so this does not imply a full visibility sweep per movement packet.
    if (unitTransformChanged || m_lastMapUpdatePosition.distance2DSq({newX, newY}) > 4.0f) /* 2.0f */
        updateMap = true;

    // A possessed creature/pet is itself the active world viewpoint. Keep the
    // explicit condition for clarity even though unit relocations are now
    // already unthrottled above.
    if (unit != nullptr && unit->m_playerControler)
        updateMap = true;

    m_position.changeCoords({newX, newY, newZ, newOrientation});

    // Pre-Cataclysm maps had no playable terrain below Z = -500 (unlike Vashj'ir/Deepholm in 4.x+)
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && !allowPorting && newZ < -500.0f)
    {
        m_position.z = 500.0f;
        sLogger.failure("setPosition: fell through map; height ported");
        result = false;
    }

    if (IsInWorld() && updateMap)
    {
        m_lastMapUpdatePosition.changeCoords({newX, newY, newZ, newOrientation});
        m_WorldMap->onObjectMoved(this);

        if (auto* player = ToPlayer(); player != nullptr && player->getGroup() &&
            player->getLastGroupPosition().distance2DSq(m_position) > 25.0f) // distance of 5.0
        {
            player->addGroupUpdateFlag(GROUP_UPDATE_FLAG_POSITION);
        }
    }

    if (unit != nullptr && unit->getVehicleKit() != nullptr)
        unit->getVehicleKit()->relocatePassengers();

    updatePositionData();

    return result;
}

void Object::updatePositionData()
{
    if (!IsInWorld())
        return;

    PositionFullTerrainStatus data;
    getWorldMap()->getFullTerrainStatusForPosition(GetPhase(), GetPositionX(), GetPositionY(), GetPositionZ(), data, MAP_ALL_LIQUIDS, getCollisionHeight());

    if (WDB::Structures::AreaTableEntry const* area = sAreaStore.lookupEntry(data.areaId))
    {
        if (area->zone == 0 && m_zoneId != area->id)
            m_zoneId = area->id;
        else if (area->zone != 0 && m_zoneId != area->zone)
            m_zoneId = area->zone;

        m_areaId = area->id;
    }

    m_outdoors = data.outdoors;
    m_staticFloorZ = data.floorZ;
    m_liquidStatus = data.liquidStatus;
}

void Object::setUpdateBits(UpdateMask* updateMask, Player* /*target*/) const
{
    *updateMask = m_updateMask;
}

void Object::setCreateBits(UpdateMask* updateMask, Player* /*target*/) const
{
    for (uint32_t i = 0; i < m_valuesCount; ++i)
        if (m_uint32Values[i] != 0)
            updateMask->SetBit(i);
}

void Object::onAttachToWorld()
{
    if (m_WorldMap && m_WorldMap->getScript())
    {
        m_WorldMap->getScript()->addObject(this);
    }

    updatePositionData();
}

void Object::registerToWorld(WorldMap& map)
{
    if (m_WorldMap == &map)
        return;

    m_WorldMap = &map;
    m_lifecycleMap = &map;
    m_instanceId = map.getInstanceId();
    m_mapId = map.getBaseMap()->getMapId();
    obj_movement_info.mapId = m_mapId;
    event_Relocate();
}

void Object::unregisterFromWorld()
{
    m_WorldMap = nullptr;
    m_instanceId = INSTANCEID_NOT_IN_WORLD;
    m_mapId = MAPID_NOT_IN_WORLD;
    event_Relocate();
}

void Object::PushToWorld(WorldMap* map)
{
    if (!map || IsInWorld())
        return;

    if ((isCreature() || isGameObject()) && map->getSpawnManager().pushToWorld(this))
        return;

    map->getObjectFactory().attachToWorld(this);
}

void Object::AddToWorld(WorldMap* map)
{
    if (!map || IsInWorld())
        return;

    if ((isCreature() || isGameObject()) && map->getSpawnManager().addToWorld(this))
        return;

    map->getObjectFactory().attachToWorld(this);
}

void Object::RemoveFromWorld(bool freeGuid)
{
    if (!IsInWorld())
        return;

    WorldMap* map = getWorldMap();
    if ((isCreature() || isGameObject()) && !freeGuid && map->getSpawnManager().removeFromWorld(this))
        return;

    if (isCreature() || isGameObject())
    {
        map->getSpawnManager().despawn(getGuid(), 0);
        return;
    }

    if (isPlayer())
    {
        map->onPlayerLeave(ToPlayer());
        return;
    }

    map->getObjectFactory().detachFromWorld(this);
}

void Object::destroy()
{
    WorldMap* map = IsInWorld() ? getWorldMap() : getLifecycleMap();
    if (!map)
        return;

    map->getSpawnManager().despawn(getGuid(), 0);
}

float Object::CalcDistance(Object const* Ob) const
{
    if (Ob != nullptr)
        return CalcDistance(this->GetPositionX(), this->GetPositionY(), this->GetPositionZ(), Ob->GetPositionX(), Ob->GetPositionY(), Ob->GetPositionZ());

    return 0xFFFF;
}

float Object::CalcDistance(float ObX, float ObY, float ObZ) const
{
    return CalcDistance(this->GetPositionX(), this->GetPositionY(), this->GetPositionZ(), ObX, ObY, ObZ);
}

float Object::CalcDistance(Object const* Oa, Object const* Ob) const
{
    if (Oa != nullptr && Ob != nullptr)
        return CalcDistance(Oa->GetPositionX(), Oa->GetPositionY(), Oa->GetPositionZ(), Ob->GetPositionX(), Ob->GetPositionY(), Ob->GetPositionZ());

    return 0xFFFF;
}

float Object::CalcDistance(Object const* Oa, float ObX, float ObY, float ObZ) const
{
    if (Oa != nullptr)
        return CalcDistance(Oa->GetPositionX(), Oa->GetPositionY(), Oa->GetPositionZ(), ObX, ObY, ObZ);

    return 0xFFFF;
}

float Object::CalcDistance(float OaX, float OaY, float OaZ, float ObX, float ObY, float ObZ) const
{
    float xdest = OaX - ObX;
    float ydest = OaY - ObY;
    float zdest = OaZ - ObZ;
    return sqrtf(zdest * zdest + ydest * ydest + xdest * xdest);
}

bool Object::IsWithinDistInMap(Object* obj, const float dist2compare) const
{
    if (obj != nullptr)
    {
        float xdest = this->GetPositionX() - obj->GetPositionX();
        float ydest = this->GetPositionY() - obj->GetPositionY();
        float zdest = this->GetPositionZ() - obj->GetPositionZ();
        return sqrtf(zdest * zdest + ydest * ydest + xdest * xdest) <= dist2compare;
    }
    return false;
}

bool Object::IsWithinLOSInMap(Object const* obj) const
{
    if (obj == nullptr)
        return false;

    if (!IsInMap(obj))
        return false;

    float ox, oy, oz;
    if (obj->isPlayer())
    {
        obj->getPosition(ox, oy, oz);
        oz += getCollisionHeight();
    }
    else
    {
        obj->getHitSpherePointFor({ GetPositionX(), GetPositionY(), GetPositionZ() + getCollisionHeight() }, ox, oy, oz);
    }

    float x, y, z;
    if (isPlayer())
    {
        getPosition(x, y, z);
        z += getCollisionHeight();
    }
    else
    {
        getHitSpherePointFor({ obj->GetPositionX(), obj->GetPositionY(), obj->GetPositionZ() + obj->getCollisionHeight() }, x, y, z);
    }

    return getWorldMap()->isInLineOfSight(LocationVector(x, y, z), LocationVector(ox, oy, oz), GetPhase(), LINEOFSIGHT_ALL_CHECKS);
}

bool Object::IsWithinLOS(LocationVector location)
{
    if (IsInWorld())
    {
        location.z += getCollisionHeight();

        float x, y, z;
        if (isPlayer())
        {
            getPosition(x, y, z);
            z += getCollisionHeight();
        }
        else
        {
            getHitSpherePointFor({ location.x, location.y, location.z }, x, y, z);
        }

        return getWorldMap()->isInLineOfSight(LocationVector(x, y, z), location, GetPhase(), LineOfSightChecks::LINEOFSIGHT_ALL_CHECKS);
    }

    return true;
}

float Object::calcAngle(float Position1X, float Position1Y, float Position2X, float Position2Y)
{
    float dx = Position2X - Position1X;
    float dy = Position2Y - Position1Y;
    double angle = 0.0f;

    // Calculate angle
    if (dx == 0.0)
    {
        if (dy == 0.0)
            angle = 0.0;
        else if (dy > 0.0)
            angle = AscEmu::Math::Pi * 0.5 /* / 2 */;
        else
            angle = AscEmu::Math::Pi * 3.0 * 0.5/* / 2 */;
    }
    else if (dy == 0.0)
    {
        if (dx > 0.0)
            angle = 0.0;
        else
            angle = AscEmu::Math::Pi;
    }
    else
    {
        if (dx < 0.0)
            angle = atanf(dy / dx) + AscEmu::Math::Pi;
        else if (dy < 0.0)
            angle = atanf(dy / dx) + (2 * AscEmu::Math::Pi);
        else
            angle = atanf(dy / dx);
    }

    // Convert to degrees
    angle = angle * float(180 / AscEmu::Math::Pi);

    // Return
    return float(angle);
}

float Object::calcRadAngle(float Position1X, float Position1Y, float Position2X, float Position2Y)
{
    double dx = double(Position2X - Position1X);
    double dy = double(Position2Y - Position1Y);
    double angle = 0.0;

    // Calculate angle
    if (dx == 0.0)
    {
        if (dy == 0.0)
            angle = 0.0;
        else if (dy > 0.0)
            angle = AscEmu::Math::Pi * 0.5/*/ 2.0*/;
        else
            angle = AscEmu::Math::Pi * 3.0 * 0.5/*/ 2.0*/;
    }
    else if (dy == 0.0)
    {
        if (dx > 0.0)
            angle = 0.0;
        else
            angle = AscEmu::Math::Pi;
    }
    else
    {
        if (dx < 0.0)
            angle = atan(dy / dx) + AscEmu::Math::Pi;
        else if (dy < 0.0)
            angle = atan(dy / dx) + (2 * AscEmu::Math::Pi);
        else
            angle = atan(dy / dx);
    }

    // Return
    return float(angle);
}

float Object::getEasyAngle(float angle)
{
    while (angle < 0)
    {
        angle = angle + 360;
    }
    while (angle >= 360)
    {
        angle = angle - 360;
    }
    return angle;
}

bool Object::inArc(float Position1X, float Position1Y, float FOV, float Orientation, float Position2X, float Position2Y)
{
    float angle = calcAngle(Position1X, Position1Y, Position2X, Position2Y);
    float lborder = getEasyAngle((Orientation - (FOV * 0.5f/*/2*/)));
    float rborder = getEasyAngle((Orientation + (FOV * 0.5f/*/2*/)));
    //sLogger.debug("Orientation: {} Angle: {} LeftBorder: {} RightBorder {}",Orientation,angle,lborder,rborder);
    if (((angle >= lborder) && (angle <= rborder)) || ((lborder > rborder) && ((angle < rborder) || (angle > lborder))))
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool Object::isInFront(Object const* target) const
{
    // check if we facing something (is the object within a 180 degree slice of our positive y axis)

    double x = target->GetPositionX() - m_position.x;
    double y = target->GetPositionY() - m_position.y;

    double angle = atan2(y, x);
    angle = (angle >= 0.0) ? angle : 2.0 * AscEmu::Math::Pi + angle;
    angle -= m_position.o;

    while (angle > AscEmu::Math::Pi)
        angle -= 2.0 * AscEmu::Math::Pi;

    while (angle < -AscEmu::Math::Pi)
        angle += 2.0 * AscEmu::Math::Pi;

    // replace AscEmu::Math::Pi in the two lines below to reduce or increase angle

    double left = -1.0 * (AscEmu::Math::Pi / 2.0);
    double right = (AscEmu::Math::Pi / 2.0);

    return((angle >= left) && (angle <= right));
}

bool Object::isInBack(Object* target)
{
    // check if we are behind something (is the object within a 180 degree slice of our negative y axis)

    double x = m_position.x - target->GetPositionX();
    double y = m_position.y - target->GetPositionY();

    double angle = atan2(y, x);
    angle = (angle >= 0.0) ? angle : 2.0 * AscEmu::Math::Pi + angle;

    // if we are a creature and have a UNIT_FIELD_TARGET then we are always facing them
    if (isCreature() && static_cast<Creature*>(this)->getTargetGuid() != 0)
    {
        Unit* pTarget = static_cast<Creature*>(this)->getAIInterface()->getCurrentTarget();
        if (pTarget != nullptr)
            angle -= double(Object::calcRadAngle(target->m_position.x, target->m_position.y, pTarget->m_position.x, pTarget->m_position.y));
        else
            angle -= target->GetOrientation();
    }
    else
        angle -= target->GetOrientation();

    while (angle > AscEmu::Math::Pi)
        angle -= 2.0 * AscEmu::Math::Pi;

    while (angle < -AscEmu::Math::Pi)
        angle += 2.0 * AscEmu::Math::Pi;

    // replace M_H_PI in the two lines below to reduce or increase angle

    double left = -1.0 * (AscEmu::Math::HalfPi / 2.0);
    double right = (AscEmu::Math::HalfPi / 2.0);

    return((angle <= left) && (angle >= right));
}

bool Object::isInArc(Object* target, float angle) // angle in degrees
{
    return inArc(GetPositionX(), GetPositionY(), angle, GetOrientation(), target->GetPositionX(), target->GetPositionY());
}

bool Object::HasInArc(float degrees, Object* target)
{
    return isInArc(target, degrees);
}

bool Object::isInRange(Object* target, float range)
{
    if (!this->IsInWorld() || !target) return false;
    float dist = CalcDistance(target);
    return(dist <= range);
}

//////////////////////////////////////////////////////////////////////////////////////////
/// SpellLog packets just to keep the code cleaner and better to read
//////////////////////////////////////////////////////////////////////////////////////////
void Object::SendSpellLog(Object* Caster, Object* Target, uint32_t Ability, uint8_t SpellLogType)
{
    if (Caster == nullptr || Target == nullptr || Ability == 0)
        return;

    SmsgSpellLogMiss sendPacket(Ability, Caster->getGuid(), Target->getGuid(), SpellLogType);
    PacketBroadcast::sendToSet(*Caster, sendPacket, true);
}

int32_t Object::event_GetInstanceID()
{
    // \return -1 for non-inworld.. so we get our shit moved to the right thread
    // \return default value is -1, if it's something else then we are/will be soon InWorld.
    // The holder of the map the object is on. m_instanceId does not tell the maps apart,
    // it is 0 on every continent and also for an object that is not in world.
    return m_WorldMap != nullptr ? m_WorldMap->getEventHolderId() : WORLD_INSTANCE;
}

void Object::activate()
{
    Active = true;
}

void Object::deactivate()
{
    Active = false;
}

void Object::setZoneId(uint32_t newZone)
{
    m_zoneId = newZone;

    if (isPlayer())
    {
        if (static_cast<Player*>(this)->getGroup())
            static_cast<Player*>(this)->addGroupUpdateFlag(GROUP_UPDATE_FLAG_ZONE);
    }
}

void Object::PlaySoundToSet(uint32_t sound_entry)
{
    SmsgPlaySound sendPacket(sound_entry, getGuid());
    PacketBroadcast::sendToSet(*this, sendPacket, true);
}

bool Object::IsInBg()
{
    return IsInWorld() && getWorldMap()->getBaseMap()->isBattlegroundOrArena();
}

uint32_t Object::GetTeam() const
{

    switch (m_factionEntry->id)
    {
        // Human
    case 1:
        // Dwarf
    case 3:
        // Nightelf
    case 4:
        // Gnome
    case 8:
        // Draenei
    case 927:
        return TEAM_ALLIANCE;

        // Orc
    case 2:
        // Undead
    case 5:
        // Tauren
    case 6:
        // Troll
    case 9:
        // Bloodelf
    case 914:
        return TEAM_HORDE;
    }

    return static_cast<uint32_t>(-1);
}

//////////////////////////////////////////////////////////////////////////////////////////
/// Manipulates the phase value, see "enum PHASECOMMANDS" in
/// Object.hpp for a longer explanation!
//////////////////////////////////////////////////////////////////////////////////////////
void Object::Phase(uint8_t command, uint32_t newphase)
{
    switch (command)
    {
    case PHASE_SET:
        m_phase = newphase;
        break;
    case PHASE_ADD:
        m_phase |= newphase;
        break;
    case PHASE_DEL:
        m_phase &= ~newphase;
        break;
    case PHASE_RESET:
        m_phase = 1;
        break;
    default:
        sLogger.failure("Object::Phase called with invalid command {}", command);
        break;
    }
}

bool Object::isInSamePhase(Object const* other) const
{
    if (other == nullptr)
        return false;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop) && m_WorldMap != nullptr && m_WorldMap == other->m_WorldMap)
    {
        if (InstanceScript const* script = m_WorldMap->getScript())
            return script->arePhasesLinked(this, other);
    }

    return (m_phase & other->m_phase) != 0;
}

void Object::outPacketToSet(uint16_t Opcode, uint16_t Len, const void* Data, bool /*self*/)
{
    if (!IsInWorld())
        return;

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (player)
            player->outPacket(Opcode, Len, Data);
    }
}

void Object::sendMessageToSet(WorldPacket* data, bool /*bToSelf*/, bool /*myteam_only*/)
{
    if (!IsInWorld())
        return;

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (player && isInSamePhase(player))
            player->sendPacket(data);
    }
}

void Object::sendMessageToSet(WorldPacket* data, Player const* skipp)
{
    if (!IsInWorld())
        return;

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (player && isInSamePhase(player) && player != skipp)
            player->sendPacket(data);
    }
}

void Object::SendCreatureChatMessageInRange(Creature* creature, uint32_t textId, Unit* target/* = nullptr*/)
{
    if (!IsInWorld())
        return;

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (!player || !player->getSession() || !isInSamePhase(player))
            continue;

        const uint32_t sessionLanguage = player->getSession()->language;

        std::string message;
        MySQLStructure::NpcScriptText const* npcScriptText = sMySQLStore.getNpcScriptText(textId);
        if (npcScriptText == nullptr)
        {
            sLogger.failure("Invalid textId: {}. This text is send by a script but not in table npc_script_text!", textId);
            return;
        }

        MySQLStructure::LocalesNpcScriptText const* lnpct = (sessionLanguage > 0) ? sMySQLStore.getLocalizedNpcScriptText(textId, sessionLanguage) : nullptr;
        if (lnpct != nullptr)
            message = lnpct->text;
        else
            message = npcScriptText->text;

        if (npcScriptText->emote != 0)
            creature->eventAddEmote((EmoteType)npcScriptText->emote, npcScriptText->duration);

        if (npcScriptText->sound != 0)
            creature->PlaySoundToSet(npcScriptText->sound);

        SmsgMessageChat data = creature->createChatPacket(npcScriptText->type, npcScriptText->language, message, target, sessionLanguage);
        player->getSession()->sendManagedPacket(data);
    }
}

Object* Object::getWorldMapObject(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getObject(wowGuid);
}

Pet* Object::getWorldMapPet(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getPet(wowGuid);
}

Unit* Object::getWorldMapUnit(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getUnit(wowGuid);
}

Player* Object::getWorldMapPlayer(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getPlayer(wowGuid);
}

Creature* Object::getWorldMapCreature(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getCreature(wowGuid);
}

GameObject* Object::getWorldMapGameObject(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getGameObject(wowGuid);
}

DynamicObject* Object::getWorldMapDynamicObject(const uint64_t& guid) const
{
    if (!IsInWorld())
        return nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    return getWorldMap()->getDynamicObject(wowGuid);
}

void Object::SendAIReaction(uint32_t reaction)
{
    SmsgAiReaction sendPacket(getGuid(), reaction);
    PacketBroadcast::sendToSet(*this, sendPacket);
}

void Object::SendDestroyObject()
{
    // 6.x+ has no destroy packet, the object leaves the range of every player with the next object update
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
    {
        for (Object* inRangePlayer : getInRangePlayersSet())
        {
            if (auto* const player = dynamic_cast<Player*>(inRangePlayer))
                player->getUpdateMgr().pushOutOfRangeGuid(m_wowGuid);
        }

        return;
    }

    SmsgDestroyObject sendPacket(getGuid());
    PacketBroadcast::sendToSet(*this, sendPacket);
}

bool Object::GetPoint(float angle, float rad, float& outx, float& outy, float& outz, bool sloppypath)
{
    if (!IsInWorld())
        return false;
    outx = GetPositionX() + rad * cos(angle);
    outy = GetPositionY() + rad * sin(angle);
    outz = getWorldMap()->getHeight(LocationVector(outx, outy, GetPositionZ() + 2));

    float waterz = getWorldMap()->getWaterLevel(outx, outy);

    outz = std::max(waterz, outz);

    MMAP::MMapManager* mmap = MMAP::MMapFactory::createOrGetMMapManager();
    dtNavMesh* nav = const_cast<dtNavMesh*>(mmap->GetNavMesh(GetMapId()));
    dtNavMeshQuery* nav_query = const_cast<dtNavMeshQuery*>(mmap->GetNavMeshQuery(GetMapId(), GetInstanceID(), MapPartitioning::currentQuerySlot()));
    //NavMeshData* nav = CollideInterface.GetNavMesh(GetMapId());

    if (nav != nullptr)
    {
        //if we can path there, go for it
        if (!isCreatureOrPlayer() || !sloppypath /*|| !static_cast<Unit*>(this)->getAIInterface()->CanCreatePath(outx, outy, outz)*/)
        {
            //raycast nav mesh to see if this place is valid
            float start[3] = {GetPositionY(), GetPositionZ() + 0.5f, GetPositionX()};
            float end[3] = {outy, outz + 0.5f, outx};
            float extents[3] = {3, 5, 3};
            dtQueryFilter filter;
            filter.setIncludeFlags(NAV_GROUND | NAV_WATER | NAV_MAGMA_SLIME);

            dtPolyRef startref;
            nav_query->findNearestPoly(start, extents, &filter, &startref, nullptr);

            float point;
            float hitNormal[3];
            float result[3];
            int numvisited;
            dtPolyRef visited[MAX_PATH_LENGTH];

            dtStatus rayresult = nav_query->raycast(startref, start, end, &filter, &point, hitNormal, visited, &numvisited, MAX_PATH_LENGTH);

            if (point <= 1.0f)
            {
                if (numvisited == 0 || rayresult == DT_FAILURE)
                {
                    result[0] = start[0];
                    result[1] = start[1];
                    result[2] = start[2];
                }
                else
                {
                    result[0] = start[0] + ((end[0] - start[0]) * point);
                    result[1] = start[1] + ((end[1] - start[1]) * point);
                    result[2] = start[2] + ((end[2] - start[2]) * point);
                    nav_query->getPolyHeight(visited[numvisited - 1], result, &result[1]);
                }

                //copy end back to function floats
                outy = result[0];
                outz = result[1];
                outx = result[2];
            }
        }
    }
    else //test against vmap if mmap isn't available
    {
        float testx, testy, testz;

        const auto mgr = VMAP::VMapFactory::createOrGetVMapManager();
        bool isHittingObject = mgr->getObjectHitPos(GetMapId(), GetPositionX(), GetPositionY(), GetPositionZ() + 2, outx, outy, outz + 2, testx, testy, testz, -0.5f);

        if (isHittingObject)
        {
            //hit something
            outx = testx;
            outy = testy;
            outz = testz;
        }

        outz = getMapHeight(LocationVector(outx, outy, outz + 2));
    }

    return true;
}

void Object::getNearPoint2D(Object* searcher, float& x, float& y, float distance2d, float absAngle)
{
    float effectiveReach = getCombatReach();

    if (searcher)
    {
        effectiveReach += searcher->getCombatReach();

        if (this != searcher)
        {
            float myHover = 0.0f, searcherHover = 0.0f;
            if (Unit const* unit = ToUnit())
                myHover = unit->getHoverHeight();
            if (Unit const* searchUnit = searcher->ToUnit())
                searcherHover = searchUnit->getHoverHeight();

            float hoverDelta = myHover - searcherHover;
            if (hoverDelta != 0.0f)
                effectiveReach = std::sqrt(std::max(effectiveReach * effectiveReach - hoverDelta * hoverDelta, 0.0f));
        }
    }

    x = GetPositionX() + (effectiveReach + distance2d) * std::cos(absAngle);
    y = GetPositionY() + (effectiveReach + distance2d) * std::sin(absAngle);
}

void Object::getNearPoint(Object* searcher, float& x, float& y, float& z, float distance2d, float absAngle)
{
    getNearPoint2D(searcher, x, y, distance2d, absAngle);
    z = GetPositionZ();
    (searcher ? searcher : this)->updateAllowedPositionZ(x, y, z);

    // if detection disabled, return first point
    if (!worldConfig.terrainCollision.isCollisionEnabled)
        return;

    // return if the point is already in LoS
    if (IsWithinLOS(LocationVector(x, y, z)))
        return;

    // remember first point
    float first_x = x;
    float first_y = y;
    float first_z = z;

    // loop in a circle to look for a point in LoS using small steps
    for (float angle = AscEmu::Math::PiF / 8; angle < AscEmu::Math::PiF * 2; angle += AscEmu::Math::PiF / 8)
    {
        getNearPoint2D(searcher, x, y, distance2d, absAngle + angle);
        z = GetPositionZ();
        (searcher ? searcher : this)->updateAllowedPositionZ(x, y, z);
        if (IsWithinLOS(LocationVector(x,y,z)))
            return;
    }

    // still not in LoS, give up and return first position found
    x = first_x;
    y = first_y;
    z = first_z;

    normalizeMapCoord(x);
    normalizeMapCoord(y);
}

void Object::getClosePoint(float& x, float& y, float& z, float size, float distance2d /*= 0*/, float relAngle /*= 0*/)
{
    // angle calculated from current orientation
    getNearPoint(nullptr, x, y, z, distance2d + size, GetOrientation() + relAngle);
}

LocationVector Object::getHitSpherePointFor(LocationVector const& dest)
{
    G3D::Vector3 vThis(GetPositionX(), GetPositionY(), GetPositionZ() + 2.0f);
    G3D::Vector3 vObj(dest.getPositionX(), dest.getPositionY(), dest.getPositionZ());
    G3D::Vector3 contactPoint = vThis + (vObj - vThis).directionOrZero() * std::min(dest.getExactDist(GetPosition()), getCombatReach());

    return LocationVector(contactPoint.x, contactPoint.y, contactPoint.z, getAbsoluteAngle(contactPoint.x, contactPoint.y));
}

void Object::getHitSpherePointFor(LocationVector const& dest, float& x, float& y, float& z) const
{
    LocationVector pos = getHitSpherePointFor(dest);
    x = pos.getPositionX();
    y = pos.getPositionY();
    z = pos.getPositionZ();
}

LocationVector Object::getHitSpherePointFor(LocationVector const& dest) const
{
    G3D::Vector3 vThis(GetPositionX(), GetPositionY(), GetPositionZ() + 2.0f);
    G3D::Vector3 vObj(dest.getPositionX(), dest.getPositionY(), dest.getPositionZ());
    G3D::Vector3 contactPoint = vThis + (vObj - vThis).directionOrZero() * std::min(dest.getExactDist(GetPosition()), getCombatReach());

    return LocationVector(contactPoint.x, contactPoint.y, contactPoint.z, getAbsoluteAngle(contactPoint.x, contactPoint.y));
}

void Object::updateGroundPositionZ(float x, float y, float& z)
{
    float new_z = getMapHeight(LocationVector(x, y, z));
    if (new_z > INVALID_HEIGHT)
        z = new_z + (ToUnit() ? ToUnit()->getHoverHeight() : 0.0f);
}

void Object::updateAllowedPositionZ(float x, float y, float& z, float* groundZ)
{
    // TODO: Allow transports to be part of dynamic vmap tree
    if (GetTransport())
    {
        if (groundZ)
            *groundZ = z + 1.0f; // dont clip inside our transport :)

        return;
    }

    if (Unit* unit = ToUnit())
    {
        if (!unit->canFly())
        {
            bool canSwim = unit->canSwim();
            float ground_z = z;
            float max_z;
            if (canSwim)
                max_z = getMapWaterOrGroundLevel(x, y, z, &ground_z);
            else
                max_z = ground_z = getMapHeight(LocationVector(x, y, z));

            if (max_z > INVALID_HEIGHT)
            {
                // hovering units cannot go below their hover height
                float hoverOffset = unit->getHoverHeight();
                max_z += hoverOffset;
                ground_z += hoverOffset;

                if (z > max_z)
                    z = max_z;
                else if (z < ground_z)
                    z = ground_z;
            }

            if (groundZ)
                *groundZ = ground_z;
        }
        else
        {
            float ground_z = getMapHeight(LocationVector(x, y, z));
            ground_z += unit->getHoverHeight();

            if (z < ground_z)
                z = ground_z;

            if (groundZ)
                *groundZ = ground_z;
        }
    }
    else
    {
        float ground_z = getMapHeight(LocationVector(x, y, z));
        if (ground_z > INVALID_HEIGHT)
            z = ground_z;

        if (groundZ)
            *groundZ = ground_z;
    }
}

LocationVector Object::getFirstCollisionPosition(float dist, float angle)
{
    LocationVector pos = GetPosition();
    movePositionToFirstCollision(pos, dist, angle);
    return pos;
}

void Object::movePositionToFirstCollision(LocationVector& pos, float dist, float angle)
{
    angle += GetOrientation();
    float destx, desty, destz;
    destx = pos.x + dist * std::cos(angle);
    desty = pos.y + dist * std::sin(angle);
    destz = pos.z;

    // Use a detour raycast to get our first collision point
    PathGenerator path(this);
    path.setUseRaycast(true);
    path.calculatePath(destx, desty, destz, false);

    // Check for valid path types before we proceed
    if (!(path.getPathType() & PATHFIND_NOT_USING_PATH))
        if (path.getPathType() & ~(PATHFIND_NORMAL | PATHFIND_SHORTCUT | PATHFIND_INCOMPLETE | PATHFIND_FARFROMPOLY_END))
            return;

    G3D::Vector3 result = path.getPath().back();
    destx = result.x;
    desty = result.y;
    destz = result.z;

    // check static LOS
    float halfHeight = getCollisionHeight() * 0.5f;
    bool col = false;

    // Unit is flying, check for potential collision via vmaps
    if (path.getPathType() & PATHFIND_NOT_USING_PATH)
    {
        col = VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(GetMapId(),
            pos.x, pos.y, pos.z + halfHeight,
            destx, desty, destz + halfHeight,
            destx, desty, destz, -0.5f);

        destz -= halfHeight;

        // Collided with static LOS object, move back to collision point
        if (col)
        {
            destx -= CONTACT_DISTANCE * std::cos(angle);
            desty -= CONTACT_DISTANCE * std::sin(angle);
            dist = std::sqrt((pos.x - destx) * (pos.x - destx) + (pos.y - desty) * (pos.y - desty));
        }
    }

    // check dynamic collision
    col = getWorldMap()->getObjectHitPos(GetPhase(),
        LocationVector(pos.x, pos.y, pos.z + halfHeight),
        LocationVector(destx, desty, destz + halfHeight),
        destx, desty, destz, -0.5f);

    destz -= halfHeight;

    // Collided with a gameobject, move back to collision point
    if (col)
    {
        destx -= CONTACT_DISTANCE * std::cos(angle);
        desty -= CONTACT_DISTANCE * std::sin(angle);
        dist = std::sqrt((pos.x - destx) * (pos.x - destx) + (pos.y - desty) * (pos.y - desty));
    }

    float groundZ = VMAP_INVALID_HEIGHT_VALUE;
    normalizeMapCoord(pos.x);
    normalizeMapCoord(pos.y);
    updateAllowedPositionZ(destx, desty, destz, &groundZ);

    pos.o = GetOrientation();
    pos.changeCoords(destx, desty, destz);

    // position has no ground under it (or is too far away)
    if (groundZ <= INVALID_HEIGHT)
    {
        if (Unit* unit = ToUnit())
        {
            // unit can fly, ignore.
            if (unit->canFly())
                return;

            // fall back to gridHeight if any
            float gridHeight = getWorldMap()->getGridHeight(pos.x, pos.y);
            if (gridHeight > INVALID_HEIGHT)
            {
                pos.z = gridHeight;
                pos.z += unit->getHoverHeight();
            }
        }
    }
}

float Object::getMapWaterOrGroundLevel(float x, float y, float z, float* ground/* = nullptr*/)
{
    return getWorldMap()->getWaterOrGroundLevel(GetPhase(), LocationVector(x, y, z), ground, isCreature() ? !static_cast<Unit*>(this)->getAuraWithAuraEffect(SPELL_AURA_WATER_WALK) : false);
}

float Object::getFloorZ()
{
    if (!IsInWorld())
        return m_staticFloorZ;

    return std::max<float>(m_staticFloorZ, getWorldMap()->getGameObjectFloor(GetPhase(), LocationVector(GetPositionX(), GetPositionY(), GetPositionZ() + getCollisionHeight())));
}

float Object::getMapHeight(LocationVector pos, bool vmap/* = true*/, float distanceToSearch/* = DEFAULT_HEIGHT_SEARCH*/)
{
    if (pos.z != MAX_HEIGHT)
        pos.z += getCollisionHeight();

    return getWorldMap()->getHeight(GetPhase(), pos, vmap, distanceToSearch);
}

float Object::getDistance(Object const* obj) const
{
    float d = getExactDist(obj->GetPosition()) - getCombatReach() - obj->getCombatReach();
    return d > 0.0f ? d : 0.0f;
}

float Object::getDistance(LocationVector const& pos) const
{
    float d = getExactDist(&pos) - getCombatReach();
    return d > 0.0f ? d : 0.0f;
}

float Object::getDistance(float x, float y, float z) const
{
    float d = getExactDist(x, y, z) - getCombatReach();
    return d > 0.0f ? d : 0.0f;
}

float Object::getDistance2d(Object const* obj) const
{
    float d = getExactDist2d(obj->GetPosition()) - getCombatReach() - obj->getCombatReach();
    return d > 0.0f ? d : 0.0f;
}

float Object::getDistance2d(float x, float y) const
{
    float d = getExactDist2d(x, y) - getCombatReach();
    return d > 0.0f ? d : 0.0f;
}

float Object::getDistanceZ(Object const* obj) const
{
    float dz = std::fabs(GetPositionZ() - obj->GetPositionZ());
    float sizefactor = getCombatReach() + obj->getCombatReach();
    float dist = dz - sizefactor;
    return (dist > 0 ? dist : 0);
}

Creature* Object::summonCreature(uint32_t entry, LocationVector position, CreatureSummonDespawnType despawnType, uint32_t duration, uint32_t spellId)
{
    if (WorldMap* map = getWorldMap())
    {
        if (Summon* summon = map->summonCreature(entry, position, nullptr, duration, this, spellId))
        {
            summon->setDespawnType(despawnType);
            return summon;
        }
    }

    return nullptr;
}

GameObject* Object::summonGameObject(uint32_t entry, LocationVector position, QuaternionData const& rot, uint32_t durationMs, GameObjectSummonType summonType)
{
    if (WorldMap* map = getWorldMap())
    {
        if (GameObject* summon = map->summonGameObject(entry, position, rot, durationMs, this))
        {
            if (isPlayer() || (isCreature() && summonType == GO_SUMMON_TIMED_OR_CORPSE_DESPAWN)) //not sure how to handle this
                ToUnit()->addGameObject(summon);

            return summon;
        }
    }

    return nullptr;
}

bool Object::GetRandomPoint(float rad, float& outx, float& outy, float& outz) { return GetPoint(Util::getRandomFloat(float(M_PI * 2)), rad, outx, outy, outz); }
bool Object::GetRandomPoint(float rad, LocationVector& out) { return GetRandomPoint(rad, out.x, out.y, out.z); }
