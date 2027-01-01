-- The quest givers of 1.12 were only marked for the Forever client (timeline 4). Their rows are for the first
-- expansion only, so a Vanilla server of the main timeline (1) reads them too. Only quests that 1.12 has.
UPDATE `creature_quest_starter` SET `timeline_mask` = `timeline_mask` | 1 WHERE `min_expansion` = 1 AND `max_expansion` = 1 AND `timeline_mask` = 4 AND `quest` IN (SELECT `entry` FROM `quest_properties` WHERE `expansion` = 1);
UPDATE `creature_quest_finisher` SET `timeline_mask` = `timeline_mask` | 1 WHERE `min_expansion` = 1 AND `max_expansion` = 1 AND `timeline_mask` = 4 AND `quest` IN (SELECT `entry` FROM `quest_properties` WHERE `expansion` = 1);
UPDATE `gameobject_quest_starter` SET `timeline_mask` = `timeline_mask` | 1 WHERE `min_expansion` = 1 AND `max_expansion` = 1 AND `timeline_mask` = 4 AND `quest` IN (SELECT `entry` FROM `quest_properties` WHERE `expansion` = 1);
UPDATE `gameobject_quest_finisher` SET `timeline_mask` = `timeline_mask` | 1 WHERE `min_expansion` = 1 AND `max_expansion` = 1 AND `timeline_mask` = 4 AND `quest` IN (SELECT `entry` FROM `quest_properties` WHERE `expansion` = 1);

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('312', '20270101-00_vanilla_quest_givers');
