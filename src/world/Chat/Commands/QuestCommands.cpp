/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Chat/ChatCommandHandler.hpp"
#include "Server/ClientProtocol.hpp"
#include "Logging/Logger.hpp"
#include "Management/ItemInterface.h"
#include "Management/ObjectMgr.hpp"
#include "Management/QuestLogEntry.hpp"
#include "Management/QuestMgr.h"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/Item.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/Script/HookInterface.hpp"
#include "Server/Script/QuestScript.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Utilities/Narrow.hpp"

uint32_t GetQuestIDFromLink(const char* questlink)
{
    if (questlink == nullptr)
        return 0;

    const char* ptr = strstr(questlink, "|Hquest:");
    if (ptr == nullptr)
    {
        return 0;
    }

    return std::stoul(ptr + 8); // quest id is just past "|Hquest:" (8 bytes)
}

std::string RemoveQuestFromPlayer(Player* plr, QuestProperties const* qst)
{
    std::string recout = "|cff00ff00";

    if (plr->hasAnyQuestInQuestSlot())
    {
        if (plr->hasQuestFinished(qst->id))
        {
            recout += "Player has already completed that quest.\n\n";
        }
        else
        {
            if (auto* questLog = plr->getQuestLogByQuestId(qst->id))
            {
                if (const auto questScript = questLog->getQuestScript())
                    questScript->OnQuestCancel(plr);

                questLog->finishAndRemove();

                // Remove all items given by the questgiver at the beginning
                for (uint32_t itemId : qst->receive_items)
                {
                    if (itemId)
                        plr->getItemInterface()->RemoveItemAmt(itemId, 1);
                }

                plr->updateNearbyQuestGameObjects();
            }
            else
            {
                recout += "No quest log entry found for that player.";
            }
        }
    }
    else
    {
        recout += "Player has no quests to remove.";
    }

    recout += "\n\n";

    return recout;
}

bool ChatCommandHandler::HandleQuestStatusCommand(const char* args, WorldSession* m_session)
{
    if (!*args) return false;

    Player* plr = GetSelectedPlayer(m_session, true, true);
    if (plr == nullptr)
        return true;

    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }
    std::string recout = "|cff00ff00";

    if (sMySQLStore.getQuestProperties(quest_id))
    {
        if (plr->hasQuestFinished(quest_id))
        {
            recout += "Player has already completed that quest.";
        }
        else
        {
            if (plr->hasQuestInQuestLog(quest_id))
                recout += "Player is currently on that quest.";
            else
                recout += "Player has NOT finished that quest.";
        }
    }
    else
    {
        recout += "Quest Id [";
        recout += args;
        recout += "] was not found and unable to add it to the player's quest log.";
    }

    recout += "\n\n";

    SendMultilineMessage(m_session, recout.c_str());

    return true;
}

bool ChatCommandHandler::HandleQuestStartCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* player = GetSelectedPlayer(m_session, true, true);
    if (player == nullptr)
        return true;

    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }
    std::string recout = "|cff00ff00";

    QuestProperties const* questProperties = sMySQLStore.getQuestProperties(quest_id);
    if (questProperties)
    {
        if (player->hasQuestFinished(quest_id))
            recout += "Player has already completed that quest.";
        else
        {
            if (player->hasQuestInQuestLog(quest_id))
            {
                recout += "Player is currently on that quest.";
            }
            else
            {
                uint8_t open_slot = player->getFreeQuestSlot();
                if (open_slot > player->getMaxQuestSlots())
                {
                    sQuestMgr.SendQuestLogFull(player);
                    recout += "Player's quest log is full.";
                }
                else
                {
                    if (questProperties->time != 0 && player->hasTimedQuestInQuestSlot())
                    {
                        sQuestMgr.SendQuestInvalid(INVALID_REASON_HAVE_TIMED_QUEST, player);
                        return true;
                    }

                    sGMLog.writefromsession(m_session, "Started quest {} [{}] for player {}.", questProperties->id, questProperties->title, player->getName());

                    auto* questLogEntry = player->createQuestLogInSlot(questProperties, open_slot);
                    questLogEntry->updatePlayerFields();

                    // If the quest should give any items on begin, give them the items.
                    for (uint32_t receive_item : questProperties->receive_items)
                    {
                        if (receive_item)
                        {
                            auto item = sObjectMgr.createItem(receive_item, player);
                            if (item == nullptr)
                                return false;

                            player->getItemInterface()->AddItemToFreeSlot(std::move(item));
                        }
                    }

                    if (questProperties->srcitem && questProperties->srcitem != questProperties->receive_items[0])
                    {
                        auto item = sObjectMgr.createItem(questProperties->srcitem, player);
                        if (item)
                        {
                            item->setStackCount(questProperties->srcitemcount ? questProperties->srcitemcount : 1);
                            player->getItemInterface()->AddItemToFreeSlot(std::move(item));
                        }
                    }

                    player->updateNearbyQuestGameObjects();
                    sHookInterface.OnQuestAccept(player, questProperties, nullptr);

                    recout += "Quest has been added to the player's quest log.";
                }
            }
        }
    }
    else
    {
        recout += "Quest Id [";
        recout += args;
        recout += "] was not found and unable to add it to the player's quest log.";
    }

    recout += "\n\n";

    SendMultilineMessage(m_session, recout.c_str());

    return true;
}

bool ChatCommandHandler::HandleQuestFinishCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* plr = GetSelectedPlayer(m_session, true, true);
    if (plr == nullptr)
        return true;

    uint32_t quest_id = std::stoul(args);
    // reward_slot is for when quest has choice of rewards (0 is the first choice, 1 is the second choice, ...)
    // reward_slot will default to 0 if none is specified
    uint32_t reward_slot;
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;

        if (strstr(args, "|r"))
            reward_slot = std::stoul(strstr(args, "|r") + 2);
        else
            reward_slot = 0;
    }
    else if (strchr(args, ' '))
    {
        reward_slot = std::stoul(strchr(args, ' ') + 1);
    }
    else
    {
        reward_slot = 0;
    }
    // currently Quest::reward_choiceitem declaration is
    // uint32_t reward_choiceitem[6];
    // so reward_slot must be 0 to 5
    if (reward_slot > 5)
        reward_slot = 0;

    std::string recout = "|cff00ff00";

    if (QuestProperties const* qst = sMySQLStore.getQuestProperties(quest_id))
    {
        if (plr->hasQuestFinished(quest_id))
        {
            recout += "Player has already completed that quest.\n\n";
        }
        else
        {
            if (auto* questLog = plr->getQuestLogByQuestId(quest_id))
            {
                uint32_t giver_id = 0;
                auto creatureResult = sMySQLStore.getWorldDBQuery("SELECT id FROM creature_quest_starter WHERE quest = %u AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0", quest_id, WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

                if (creatureResult)
                {
                    Field* creatureFields = creatureResult->fetch();
                    giver_id = creatureFields[0].asUint32();
                }
                else
                {
                    auto objectResult = sMySQLStore.getWorldDBQuery("SELECT id FROM gameobject_quest_starter WHERE quest = %u AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0", quest_id, WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
                    if (objectResult)
                    {
                        Field* objectFields = objectResult->fetch();
                        giver_id = objectFields[0].asUint32();
                    }
                }

                if (giver_id == 0)
                {
                    systemMessage(m_session, "Unable to find quest giver creature or object.");
                }
                else
                {
                    // I need some way to get the guid without targeting the creature or looking through all the spawns...
                    Object* questGiver = nullptr;

                    for (auto* pCreature: plr->getWorldMap()->getCreatures())
                    {
                        if (pCreature)
                        {
                            if (pCreature->getEntry() == giver_id) //found creature
                            {
                                questGiver = pCreature;
                            }
                        }
                    }

                    if (questGiver)
                    {
                        greenSystemMessage(m_session, "Found a quest_giver creature.");
                        sQuestMgr.OnActivateQuestGiver(questGiver, plr);
                        sQuestMgr.GiveQuestRewardReputation(plr, qst, questGiver);
                    }
                    else
                        redSystemMessage(m_session, "Unable to find quest_giver object.");
                }

                questLog->finishAndRemove();
                recout += "Player was on that quest, but has now completed it.";
            }
            else
            {
                recout += "The quest has now been completed for that player.";
            }

            sGMLog.writefromsession(m_session, "Completed quest {} [{}] for player {}.", quest_id, qst->title, plr->getName());
            sQuestMgr.BuildQuestComplete(plr, qst);
            plr->addQuestToFinished(quest_id);

            // Quest Rewards : Copied from QuestMgr::OnQuestFinished()
            // Reputation reward
            for (uint8_t z = 0; z < 6; z++)
            {
                if (qst->reward_repfaction[z])
                {
                    int32_t amt = 0;
                    uint32_t fact = qst->reward_repfaction[z];
                    if (qst->reward_repvalue[z])
                        amt = qst->reward_repvalue[z];

                    if (qst->reward_replimit && (plr->getFactionStanding(fact) >= (int32_t)qst->reward_replimit))
                        continue;

                    amt = Util::float2int32(amt * worldConfig.getFloatRate(RATE_QUESTREPUTATION));
                    plr->modFactionStanding(fact, amt);
                }
            }
            // Static Item reward
            for (uint8_t i = 0; i < 4; ++i)
            {
                if (qst->reward_item[i])
                {
                    ItemProperties const* proto = sMySQLStore.getItemProperties(qst->reward_item[i]);
                    if (!proto)
                    {
                        sLogger.failure("Invalid item prototype in quest reward! ID {}, quest {}", qst->reward_item[i], qst->id);
                    }
                    else
                    {
                        auto* item_add = plr->getItemInterface()->FindItemLessMax(qst->reward_item[i], qst->reward_itemcount[i], false);
                        if (!item_add)
                        {
                            auto slotresult = plr->getItemInterface()->FindFreeInventorySlot(proto);
                            if (!slotresult.Result)
                            {
                                plr->getItemInterface()->buildInventoryChangeError(nullptr, nullptr, INV_ERR_INVENTORY_FULL);
                            }
                            else
                            {
                                auto item = sObjectMgr.createItem(qst->reward_item[i], plr);
                                if (item)
                                {
                                    item->setStackCount(uint32_t(qst->reward_itemcount[i]));
                                    plr->getItemInterface()->SafeAddItem(std::move(item), slotresult.ContainerSlot, slotresult.Slot);
                                }
                            }
                        }
                        else
                        {
                            item_add->setStackCount(item_add->getStackCount() + qst->reward_itemcount[i]);
                            item_add->m_isDirty = true;
                        }
                    }
                }
            }
            // Choice Rewards -- Defaulting to choice 0 for ".quest complete" command
            if (qst->reward_choiceitem[reward_slot])
            {
                ItemProperties const* proto = sMySQLStore.getItemProperties(qst->reward_choiceitem[reward_slot]);
                if (!proto)
                {
                    sLogger.failure("Invalid item prototype in quest reward! ID {}, quest {}", qst->reward_choiceitem[reward_slot], qst->id);
                }
                else
                {
                    auto item_add = plr->getItemInterface()->FindItemLessMax(qst->reward_choiceitem[reward_slot], qst->reward_choiceitemcount[reward_slot], false);
                    if (!item_add)
                    {
                        auto slotresult = plr->getItemInterface()->FindFreeInventorySlot(proto);
                        if (!slotresult.Result)
                        {
                            plr->getItemInterface()->buildInventoryChangeError(nullptr, nullptr, INV_ERR_INVENTORY_FULL);
                        }
                        else
                        {
                            auto item = sObjectMgr.createItem(qst->reward_choiceitem[reward_slot], plr);
                            if (item)
                            {
                                item->setStackCount(uint32_t(qst->reward_choiceitemcount[reward_slot]));
                                plr->getItemInterface()->SafeAddItem(std::move(item), slotresult.ContainerSlot, slotresult.Slot);
                            }
                        }
                    }
                    else
                    {
                        item_add->setStackCount(item_add->getStackCount() + qst->reward_choiceitemcount[reward_slot]);
                        item_add->m_isDirty = true;
                    }
                }
            }
            // if daily then append to finished dailies
            if (qst->is_repeatable == DEFINE_QUEST_REPEATABLE_DAILY)
                plr->addQuestIdToFinishedDailies(qst->id);
            // Remove quests that are listed to be removed on quest complete.
            std::set<uint32_t>::iterator iter = qst->remove_quest_list.begin();
            for (; iter != qst->remove_quest_list.end(); ++iter)
            {
                if (!plr->hasQuestFinished((*iter)))
                    plr->addQuestToFinished((*iter));
            }

            plr->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_COMPLETE_QUEST_COUNT, 1, 0, 0);
            if (qst->reward_money > 0)
            {
                // Money reward
                // Check they don't have more than the max gold
                if (worldConfig.player.isGoldCapEnabled && (plr->getCoinage() + qst->reward_money) <= worldConfig.player.limitGoldAmount)
                {
                    plr->modCoinage(qst->reward_money);
                }
                plr->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_QUEST_REWARD_GOLD, qst->reward_money, 0, 0);
            }

            plr->updateNearbyQuestGameObjects();

            plr->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_COMPLETE_QUESTS_IN_ZONE, qst->zone_id, 0, 0);
            plr->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_COMPLETE_QUEST, qst->id, 0, 0);
        }
    }
    else
    {
        recout += "Quest Id [";
        recout += args;
        recout += "] was not found and unable to add it to the player's quest log.";
    }

    recout += "\n\n";

    SendMultilineMessage(m_session, recout.c_str());

    return true;
}

bool ChatCommandHandler::HandleQuestFailCommand(const char *args, WorldSession* m_session)
{
    if (args == nullptr)
        return false;

    const uint32_t questId = static_cast<uint32_t>(atoi(args));
    if (questId == 0)
        return false;

    Player* player = m_session->GetPlayer();

    if (auto* questLog = player->getQuestLogByQuestId(questId))
    {
        questLog->sendQuestFailed();
        return true;
    }

    redSystemMessage(m_session, "quest {} not found in player's questlog", questId);
    return false;

}

bool ChatCommandHandler::HandleQuestItemCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    std::string my_item_lookup = "SELECT item, item_count FROM gameobject_quest_item_binding WHERE quest = " + std::string(args);

    auto result = WorldDatabase.query(my_item_lookup.c_str());
    std::string recout;
    if (!result)
    {
        recout = "|cff00ccffNo matches found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }
    recout = "|cff00ff00Quest item matches: itemid: count -> Name\n\n";
    SendMultilineMessage(m_session, recout.c_str());

    uint32_t count = 0;
    do
    {
        Field* fields = result->fetch();
        uint32_t id = fields[0].asUint32();
        std::string itemid = std::to_string(id);
        std::string itemcnt = std::to_string(fields[1].asUint32());
        auto tmpItem = sMySQLStore.getItemProperties(id);
        if (tmpItem != nullptr)
        {
            recout = "|cff00ccff";
            recout += itemid;
            recout += ": ";
            recout += itemcnt;
            recout += " -> ";
            recout += tmpItem->Name;
            recout += "\n";
        }
        else
            recout = "|cffff0000Invalid Item!\n";


        SendMultilineMessage(m_session, recout.c_str());

        ++count;

        if (count == 25)
        {
            redSystemMessage(m_session, "More than 25 results returned. aborting.");
            break;
        }
    }
    while (result->nextRow());

    return true;
}

bool ChatCommandHandler::HandleQuestGiverCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    std::string recout;

    std::string my_query1 = "SELECT id FROM creature_quest_starter WHERE quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto objectResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    if (objectResult1)
    {
        Field* fields = objectResult1->fetch();
        std::string creatureId1 = std::to_string(fields[0].asUint32());

        std::string creatureName1 = "N/A";
        CreatureProperties const* creatureResult1 = sMySQLStore.getCreatureProperties(std::stoul(creatureId1.c_str()));
        if (creatureResult1)
        {
            creatureName1 = creatureResult1->Name;

            my_query1 = "SELECT id FROM creature_spawns WHERE entry = " + creatureId1 + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
            auto spawnResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

            std::string spawnId1;
            if (spawnResult1)
            {
                fields = spawnResult1->fetch();
                spawnId1 = fields[0].asCString();
            }
            else
                spawnId1 = "N/A";

            recout = "|cff00ccffQuest Starter found: creature id, spawnid, name\n\n";
            SendMultilineMessage(m_session, recout.c_str());

            recout = "|cff00ccff";
            recout += creatureId1;
            recout += ", ";
            recout += spawnId1;
            recout += ", ";
            recout += creatureName1;
            recout += "\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
        else
        {
            recout = "|cff00ccffNo creature quest starter info found.\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }

    }
    else
    {
        recout = "|cff00ccffNo creature quest starters found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
    }

    std::string my_query2 = "SELECT id FROM gameobject_quest_starter WHERE quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto objectResult2 = WorldDatabase.query(my_query2.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    if (objectResult2)
    {
        Field* fields = objectResult2->fetch();
        std::string itemId2 = std::to_string(fields[0].asUint32());

        std::string itemName2 = "N/A";
        ItemProperties const* itemResult2 = sMySQLStore.getItemProperties(std::stoul(itemId2.c_str()));
        if (itemResult2)
        {
            itemName2 = itemResult2->Name;

            my_query2 = "SELECT id FROM gameobject_spawns WHERE entry = " + itemId2 + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
            auto spawnResult2 = WorldDatabase.query(my_query2.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

            std::string spawnId2;
            if (spawnResult2)
            {
                fields = spawnResult2->fetch();
                spawnId2 = fields[0].asCString();
            }
            else
                spawnId2 = "N/A";

            recout = "|cff00ccffQuest starter found: object id, spawnid, name\n\n";
            SendMultilineMessage(m_session, recout.c_str());

            recout = "|cff00ccff";
            recout += itemId2;
            recout += ", ";
            recout += spawnId2;
            recout += ", ";
            recout += itemName2;
            recout += "\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
        else
        {
            recout = "|cff00ccffNo object quest starter info found.\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
    }
    else
    {
        recout = "|cff00ccffNo object quest starters found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
    }

    return true;
}

bool ChatCommandHandler::HandleQuestListCommand(const char* args, WorldSession* m_session)
{
    uint32_t quest_giver = 0;
    if (*args)
        quest_giver = std::stoul(args);
    else
    {
        WoWGuid wowGuid;
        wowGuid.init(m_session->GetPlayer()->getTargetGuid());
        if (wowGuid.getRawGuid() == 0)
        {
            systemMessage(m_session, "You must target an npc or specify an id.");
            return true;
        }

        Creature* unit = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
        if (unit)
        {
            if (!unit->isQuestGiver())
            {
                systemMessage(m_session, "Unit is not a valid quest giver.");
                return true;
            }

            if (!unit->HasQuests())
            {
                systemMessage(m_session, "NPC does not have any quests.");
                return true;
            }

            quest_giver = unit->getEntry();
        }
    }

    std::string recout = "|cff00ff00Quest matches: id: title\n\n";
    SendMultilineMessage(m_session, recout.c_str());

    uint32_t count = 0;
    uint32_t quest_id = 0;
    QuestProperties const* qst;
    Field* fields;

    if (quest_giver != 0)
    {
        auto creatureResult = WorldDatabase.query("SELECT quest FROM creature_quest_starter WHERE id = %u AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0", quest_giver, WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

        if (!creatureResult)
        {
            recout = "|cff00ccffNo quests found for the specified NPC id.\n\n";
            SendMultilineMessage(m_session, recout.c_str());
            return true;
        }

        do
        {
            fields = creatureResult->fetch();
            quest_id = fields[0].asUint32();

            qst = sMySQLStore.getQuestProperties(quest_id);
            if (qst == nullptr)
                continue;

            std::string qid = std::to_string(quest_id);
            std::string qname = qst->title;

            recout = "|cff00ccff";
            recout += qid;
            recout += ": ";
            recout += qname;
            recout += "\n";

            SendMultilineMessage(m_session, recout.c_str());

            ++count;

            if (count == 25)
            {
                redSystemMessage(m_session, "More than 25 results returned. aborting.");
                break;
            }
        }
        while (creatureResult->nextRow());
    }

    if (count == 0)
    {
        recout = "|cff00ccffNo matches found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
    }

    return true;
}

bool ChatCommandHandler::HandleQuestAddStartCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());

    if (wowGuid.getCounter() == 0)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    Creature* unit = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (!unit)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    if (!unit->isQuestGiver())
    {
        systemMessage(m_session, "Unit is not a valid quest giver.");
        return false;
    }

    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }

    QuestProperties const* qst = sMySQLStore.getQuestProperties(quest_id);
    if (qst == nullptr)
    {
        systemMessage(m_session, "Invalid quest selected, unable to add quest to the specified NPC.");
        return false;
    }

    std::string quest_giver = std::to_string(unit->getEntry());

    std::string my_query1 = "SELECT id FROM creature_quest_starter WHERE id = " + quest_giver + " AND quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto selectResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (selectResult1)
    {
        systemMessage(m_session, "Quest was already found for the specified NPC.");
    }
    else
    {
        std::string my_insert1 = "INSERT INTO creature_quest_starter (id, quest, min_expansion, max_expansion, timeline_mask) VALUES (" + quest_giver + "," + std::string(args) + ", %u, %u, %u)";
        WorldDatabase.query(my_insert1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    }

    sQuestMgr.LoadExtraQuestStuff();

    unit->_LoadQuests();

    std::string qname = qst->title;

    std::string recout = "|cff00ff00Added Quest to NPC as starter: ";
    recout += "|cff00ccff";
    recout += qname;
    recout += "\n\n";
    SendMultilineMessage(m_session, recout.c_str());
    sGMLog.writefromsession(m_session, "Added starter of quest {} [{}] to NPC {} [{}]", qst->id, qst->title, unit->getEntry(), unit->GetCreatureProperties()->Name);

    return true;
}

bool ChatCommandHandler::HandleQuestAddFinishCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());

    if (wowGuid.getRawGuid() == 0)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    Creature* unit = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (!unit)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    if (!unit->isQuestGiver())
    {
        systemMessage(m_session, "Unit is not a valid quest giver.");
        return false;
    }

    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }

    QuestProperties const* qst = sMySQLStore.getQuestProperties(quest_id);
    if (qst == nullptr)
    {
        systemMessage(m_session, "Invalid quest selected, unable to add quest to the specified NPC.");
        return false;
    }

    std::string quest_giver = std::to_string(unit->getEntry());

    std::string my_query1 = "SELECT id FROM creature_quest_finisher WHERE id = " + quest_giver + " AND quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto selectResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (selectResult1)
    {
        systemMessage(m_session, "Quest was already found for the specified NPC.");
    }
    else
    {
        std::string my_insert1 = "INSERT INTO creature_quest_finisher (id, quest, min_expansion, max_expansion, timeline_mask) VALUES (" + quest_giver + "," + std::string(args) + ", %u, %u, %u)";
        WorldDatabase.query(my_insert1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    }

    sQuestMgr.LoadExtraQuestStuff();

    QuestRelation* qstrel = nullptr;
    qstrel->qst = qst;
    qstrel->type = QUESTGIVER_QUEST_END;

    unit->_LoadQuests();

    std::string qname = qst->title;

    std::string recout = "|cff00ff00Added Quest to NPC as finisher: ";
    recout += "|cff00ccff";
    recout += qname;
    recout += "\n\n";
    SendMultilineMessage(m_session, recout.c_str());
    sGMLog.writefromsession(m_session, "Added finisher of quest {} [{}] to NPC {} [{}]", qst->id, qst->title, unit->getEntry(), unit->GetCreatureProperties()->Name);

    return true;
}

bool ChatCommandHandler::HandleQuestAddBothCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    bool bValid = ChatCommandHandler::HandleQuestAddStartCommand(args, m_session);

    if (bValid)
        ChatCommandHandler::HandleQuestAddFinishCommand(args, m_session);

    return true;
}

bool ChatCommandHandler::HandleQuestDelStartCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());

    if (wowGuid.getRawGuid() == 0)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    Creature* unit = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (!unit)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    if (!unit->isQuestGiver())
    {
        systemMessage(m_session, "Unit is not a valid quest giver.");
        return false;
    }

    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }

    QuestProperties const* qst = sMySQLStore.getQuestProperties(quest_id);
    if (qst == nullptr)
    {
        systemMessage(m_session, "Invalid Quest selected.");
        return false;
    }

    std::string quest_giver = std::to_string(unit->getEntry());

    std::string my_query1 = "SELECT id FROM creature_quest_starter WHERE id = " + quest_giver + " AND quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto selectResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (selectResult1 == nullptr)
    {
        systemMessage(m_session, "Quest was NOT found for the specified NPC.");
        return false;
    }

    std::string my_delete1 = "DELETE FROM creature_quest_starter WHERE id = " + quest_giver + " AND quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    WorldDatabase.query(my_delete1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    sQuestMgr.LoadExtraQuestStuff();

    QuestRelation* qstrel = nullptr;
    qstrel->qst = qst;
    qstrel->type = QUESTGIVER_QUEST_START;

    unit->_LoadQuests();

    std::string qname = qst->title;

    std::string recout = "|cff00ff00Deleted Quest from NPC: ";
    recout += "|cff00ccff";
    recout += qname;
    recout += "\n\n";
    SendMultilineMessage(m_session, recout.c_str());
    sGMLog.writefromsession(m_session, "Deleted starter of quest {} [{}] to NPC {} [{}]", qst->id, qst->title, unit->getEntry(), unit->GetCreatureProperties()->Name);

    return true;
}

bool ChatCommandHandler::HandleQuestDelFinishCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());
    if (wowGuid.getCounter() == 0)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    Creature* unit = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (!unit)
    {
        systemMessage(m_session, "You must target an npc.");
        return false;
    }

    if (!unit->isQuestGiver())
    {
        systemMessage(m_session, "Unit is not a valid quest giver.");
        return false;
    }

    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }

    QuestProperties const* qst = sMySQLStore.getQuestProperties(quest_id);
    if (qst == nullptr)
    {
        systemMessage(m_session, "Invalid Quest selected.");
        return false;
    }

    std::string quest_giver = std::to_string(unit->getEntry());

    std::string my_query1 = "SELECT id FROM creature_quest_finisher WHERE id = " + quest_giver + " AND quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto selectResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (selectResult1 == nullptr)
    {
        systemMessage(m_session, "Quest was NOT found for the specified NPC.");
        return true;
    }

    std::string my_delete1 = "DELETE FROM creature_quest_finisher WHERE id = " + quest_giver + " AND quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    WorldDatabase.query(my_delete1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    sQuestMgr.LoadExtraQuestStuff();

    unit->_LoadQuests();

    std::string qname = qst->title;

    std::string recout = "|cff00ff00Deleted Quest from NPC: ";
    recout += "|cff00ccff";
    recout += qname;
    recout += "\n\n";
    SendMultilineMessage(m_session, recout.c_str());
    sGMLog.writefromsession(m_session, "Deleted finisher of quest {} [{}] to NPC {} [{}]", qst->id, qst->title, unit->getEntry(), unit->GetCreatureProperties()->Name);

    return true;
}

bool ChatCommandHandler::HandleQuestDelBothCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    bool bValid = ChatCommandHandler::HandleQuestDelStartCommand(args, m_session);

    if (bValid)
        ChatCommandHandler::HandleQuestDelFinishCommand(args, m_session);

    return true;
}

bool ChatCommandHandler::HandleQuestFinisherCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    std::string recout;

    std::string my_query1 = "SELECT id FROM creature_quest_finisher WHERE quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto objectResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    if (objectResult1)
    {
        Field* fields = objectResult1->fetch();
        std::string creatureId1 = std::to_string(fields[0].asUint32());

        std::string creatureName1 = "N/A";
        CreatureProperties const* creatureResult1 = sMySQLStore.getCreatureProperties(std::stoul(creatureId1.c_str()));

        if (creatureResult1)
        {
            creatureName1 = creatureResult1->Name;

            my_query1 = "SELECT id FROM creature_spawns WHERE entry = " + creatureId1 + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
            auto spawnResult1 = WorldDatabase.query(my_query1.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

            std::string spawnId1;
            if (spawnResult1)
            {
                fields = spawnResult1->fetch();
                spawnId1 = fields[0].asCString();
            }
            else
                spawnId1 = "N/A";

            recout = "|cff00ccffQuest Finisher found: creature id, spawnid, name\n\n";
            SendMultilineMessage(m_session, recout.c_str());

            recout = "|cff00ccff";
            recout += creatureId1;
            recout += ", ";
            recout += spawnId1;
            recout += ", ";
            recout += creatureName1;
            recout += "\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
        else
        {
            recout = "|cff00ccffNo creature quest finisher info found.\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
    }
    else
    {
        recout = "|cff00ccffNo creature quest finishers found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
    }

    std::string my_query2 = "SELECT id FROM gameobject_quest_finisher WHERE quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto objectResult2 = WorldDatabase.query(my_query2.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    if (objectResult2)
    {
        Field* fields = objectResult2->fetch();
        std::string itemId2 = std::to_string(fields[0].asUint32());

        std::string itemName2 = "N/A";
        ItemProperties const* itemResult2 = sMySQLStore.getItemProperties(std::stoul(itemId2.c_str()));
        if (itemResult2)
        {
            itemName2 = itemResult2->Name;

            my_query2 = "SELECT id FROM gameobject_spawns WHERE entry = " + itemId2 + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
            auto spawnResult2 = WorldDatabase.query(my_query2.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

            std::string spawnId2;
            if (spawnResult2)
            {
                fields = spawnResult2->fetch();
                spawnId2 = fields[0].asCString();
            }
            else
                spawnId2 = "N/A";

            recout = "|cff00ccffQuest Finisher found: object id, spawnid, name\n\n";
            SendMultilineMessage(m_session, recout.c_str());

            recout = "|cff00ccff";
            recout += itemId2;
            recout += ", ";
            recout += spawnId2;
            recout += ", ";
            recout += itemName2;
            recout += "\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
        else
        {
            recout = "|cff00ccffNo object quest finisher info found.\n\n";
            SendMultilineMessage(m_session, recout.c_str());
        }
    }
    else
    {
        recout = "|cff00ccffNo object quest finishers found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
    }

    return true;
}

bool ChatCommandHandler::HandleQuestStarterSpawnCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    std::string recout;

    std::string my_query = "SELECT id FROM creature_quest_starter WHERE quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto objectResult = WorldDatabase.query(my_query.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    std::string starterId;
    if (objectResult)
    {
        Field* fields = objectResult->fetch();
        starterId = std::to_string(fields[0].asUint32());
    }
    else
    {
        recout = "|cff00ccffNo quest starter NPCs found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }

    std::string starterName = "N/A";
    CreatureProperties const* creatureResult = sMySQLStore.getCreatureProperties(std::stoul(starterId.c_str()));
    if (creatureResult)
    {
        starterName = creatureResult->Name;
    }
    else
    {
        recout = "|cff00ccffNo quest starter info found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }

    my_query = "SELECT map, position_x, position_y, position_z FROM creature_spawns WHERE entry = " + starterId + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto spawnResult = WorldDatabase.query(my_query.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    if (!spawnResult)
    {
        recout = "|cff00ccffNo spawn location for quest starter was found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }

    Field* fields = spawnResult->fetch();
    uint32_t locmap = fields[0].asUint32();
    float x = fields[1].asFloat();
    float y = fields[2].asFloat();
    float z = fields[3].asFloat();

    recout = "|cff00ccffPorting to Quest Starter/Giver: id, name\n\n";
    SendMultilineMessage(m_session, recout.c_str());

    recout = "|cff00ccff";
    recout += starterId;
    recout += ", ";
    recout += starterName;
    recout += "\n\n";
    SendMultilineMessage(m_session, recout.c_str());

    m_session->GetPlayer()->safeTeleport(locmap, 0, LocationVector(x, y, z));

    return true;
}

bool ChatCommandHandler::HandleQuestFinisherSpawnCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    std::string recout;

    std::string my_query = "SELECT id FROM creature_quest_finisher WHERE quest = " + std::string(args) + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto objectResult = WorldDatabase.query(my_query.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    std::string finisherId;
    if (objectResult)
    {
        Field* fields = objectResult->fetch();
        finisherId = std::to_string(fields[0].asUint32());
    }
    else
    {
        recout = "|cff00ccffNo quest finisher NPCs found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }

    std::string finisherName = "N/A";
    CreatureProperties const* creatureResult = sMySQLStore.getCreatureProperties(std::stoul(finisherId.c_str()));
    if (creatureResult)
    {
        finisherName = creatureResult->Name;
    }
    else
    {
        recout = "|cff00ccffNo quest finisher info found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }

    my_query = "SELECT map, position_x, position_y, position_z FROM creature_spawns WHERE entry = " + finisherId + " AND min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0";
    auto spawnResult = WorldDatabase.query(my_query.c_str(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());

    if (!spawnResult)
    {
        recout = "|cff00ccffNo spawn location for quest finisher was found.\n\n";
        SendMultilineMessage(m_session, recout.c_str());
        return true;
    }

    Field* fields = spawnResult->fetch();
    uint32_t locmap = fields[0].asUint32();
    float x = fields[1].asFloat();
    float y = fields[2].asFloat();
    float z = fields[3].asFloat();

    recout = "|cff00ccffPorting to Quest Finisher: id, name\n\n";
    SendMultilineMessage(m_session, recout.c_str());

    recout = "|cff00ccff";
    recout += finisherId;
    recout += ", ";
    recout += finisherName;
    recout += "\n\n";
    SendMultilineMessage(m_session, recout.c_str());

    m_session->GetPlayer()->safeTeleport(locmap, 0, LocationVector(x, y, z));

    return true;
}

bool ChatCommandHandler::HandleQuestLoadCommand(const char* /*args*/, WorldSession* m_session)
{
    blueSystemMessage(m_session, "Load of quests from the database has been initiated ...");
    auto startTime = Util::TimeNow();

    sQuestMgr.LoadExtraQuestStuff();

    blueSystemMessage(m_session, "Load completed in {} ms.", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());

    if (wowGuid.getRawGuid() == 0)
        return true;

    Creature* unit = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (!unit)
        return true;

    if (!unit->isQuestGiver())
        return true;

    // If player targeted a questgiver assume they want the NPC reloaded, too
    unit->_LoadQuests();

    return true;
}

bool ChatCommandHandler::HandleQuestRemoveCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* plr = GetSelectedPlayer(m_session, true, true);
    if (plr == nullptr)
        return true;

    std::string recout = "";
    uint32_t quest_id = std::stoul(args);
    if (quest_id == 0)
    {
        quest_id = GetQuestIDFromLink(args);
        if (quest_id == 0)
            return false;
    }

    QuestProperties const* qst = sMySQLStore.getQuestProperties(quest_id);
    if (qst)
    {
        recout = RemoveQuestFromPlayer(plr, qst);
        sGMLog.writefromsession(m_session, "Removed quest {} [{}] from player {}.", qst->id, qst->title, plr->getName());
    }
    else
        recout = "Invalid quest selected, unable to remove.\n\n";

    systemMessage(m_session, recout.c_str());

    return true;
}

bool ChatCommandHandler::HandleQuestRewardCommand(const char* args, WorldSession* m_session)
{
    if (!*args) return false;

    std::stringstream recout;

    uint32_t qu_id = std::stoul(args);
    if (qu_id == 0)
    {
        qu_id = GetQuestIDFromLink(args);
        if (qu_id == 0)
            return false;
    }

    QuestProperties const* q = sMySQLStore.getQuestProperties(qu_id);
    if (q)
    {
        for (uint32_t r = 0; r < q->count_reward_item; ++r)
        {
            uint32_t itemid = q->reward_item[r];
            ItemProperties const* itemProto = sMySQLStore.getItemProperties(itemid);
            if (!itemProto)
            {
                recout << "Unknown item id %lu" << itemid;
                sLogger.failure("WORLD: Unknown item id 0x{:08X}", itemid);
            }
            else
            {
                recout << "Reward (" << itemid << "): " << sMySQLStore.getItemLinkByProto(itemProto, m_session->language);
                if (q->reward_itemcount[r] == 1)
                    recout << "\n";
                else
                    recout << "[x" << q->reward_itemcount[r] << "]\n";
            }
        }
        for (uint32_t r = 0; r < q->count_reward_choiceitem; ++r)
        {
            uint32_t itemid = q->reward_choiceitem[r];
            ItemProperties const* itemProto = sMySQLStore.getItemProperties(itemid);
            if (!itemProto)
            {
                recout << "Unknown item id %lu" << itemid;
                sLogger.failure("WORLD: Unknown item id 0x{:08X}", itemid);
            }
            else
            {
                recout << "Reward choice (" << itemid << "): " << sMySQLStore.getItemLinkByProto(itemProto, m_session->language);
                if (q->reward_choiceitemcount[r] == 1)
                    recout << "\n";
                else
                    recout << "[x" << q->reward_choiceitemcount[r] << "]\n";
            }
        }
        if ((q->count_reward_choiceitem == 0) && (q->count_reward_item == 0))
        {
            recout << "Quest " << qu_id << " has no item rewards.";
        }
    }
    else
    {
        recout << "Quest ID " << qu_id << " not found.\n";
        sLogger.failure("Quest ID {} not found.", qu_id);
    }

    SendMultilineMessage(m_session, recout.str().data());

    return true;
}
