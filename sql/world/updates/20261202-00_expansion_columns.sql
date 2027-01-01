-- 52 tables: rebuilt with expansion columns in place of the build columns, timeline_mask (1 main, 2 classic, 4 forever) joins the ranges
DROP TABLE IF EXISTS `achievement_criteria_requirement_new`;
CREATE TABLE `achievement_criteria_requirement_new` (
  `criteria_id` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '12',
  `requirement` tinyint unsigned NOT NULL DEFAULT '0',
  `param1` int unsigned NOT NULL DEFAULT '0',
  `param2` int unsigned NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`criteria_id`,`min_expansion`,`requirement`,`timeline_mask`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `criteria_id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `requirement`, `param1`, `param2`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `achievement_criteria_requirement` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `achievement_criteria_requirement` TO `achievement_criteria_requirement_old`, `achievement_criteria_requirement_new` TO `achievement_criteria_requirement`;
DROP TABLE `achievement_criteria_requirement_old`;
DROP TABLE IF EXISTS `creature_ai_scripts_new`;
CREATE TABLE `creature_ai_scripts_new` (
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `entry` int unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0',
  `phase` tinyint unsigned NOT NULL DEFAULT '0',
  `event` tinyint unsigned NOT NULL DEFAULT '0',
  `action` tinyint unsigned NOT NULL DEFAULT '0',
  `maxCount` tinyint unsigned NOT NULL DEFAULT '0',
  `chance` float unsigned NOT NULL DEFAULT '1',
  `spell` int unsigned NOT NULL DEFAULT '0',
  `spell_type` int NOT NULL DEFAULT '0',
  `triggered` tinyint(1) NOT NULL DEFAULT '0',
  `target` tinyint NOT NULL DEFAULT '0',
  `cooldownMin` int NOT NULL DEFAULT '0',
  `cooldownMax` int unsigned NOT NULL DEFAULT '0',
  `minHealth` float NOT NULL DEFAULT '0',
  `maxHealth` float NOT NULL DEFAULT '100',
  `textId` int unsigned NOT NULL DEFAULT '0',
  `misc1` int NOT NULL DEFAULT '0',
  `comments` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci,
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  UNIQUE KEY `entry` (`min_expansion`,`max_expansion`,`entry`,`difficulty`,`phase`,`spell`,`event`,`action`,`textId`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='AI System'
SELECT IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `entry`, `difficulty`, `phase`, `event`, `action`, `maxCount`, `chance`, `spell`, `spell_type`, `triggered`, `target`, `cooldownMin`, `cooldownMax`, `minHealth`, `maxHealth`, `textId`, `misc1`, `comments`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `creature_ai_scripts` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `creature_ai_scripts` TO `creature_ai_scripts_old`, `creature_ai_scripts_new` TO `creature_ai_scripts`;
DROP TABLE `creature_ai_scripts_old`;
DROP TABLE IF EXISTS `creature_difficulty_new`;
CREATE TABLE `creature_difficulty_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty_1` int unsigned NOT NULL DEFAULT '0' COMMENT 'Dungeon heroic / Raid 25 man',
  `difficulty_2` int unsigned NOT NULL DEFAULT '0' COMMENT 'Raid heroic 10 man',
  `difficulty_3` int unsigned NOT NULL DEFAULT '0' COMMENT 'Raid heroic 25 man',
  PRIMARY KEY (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Creature System'
SELECT `creature_difficulty`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `creature_difficulty`.`difficulty_1`, `creature_difficulty`.`difficulty_2`, `creature_difficulty`.`difficulty_3`
FROM `creature_difficulty` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `creature_difficulty` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `creature_difficulty`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `creature_difficulty` TO `creature_difficulty_old`, `creature_difficulty_new` TO `creature_difficulty`;
DROP TABLE `creature_difficulty_old`;
DROP TABLE IF EXISTS `creature_initial_equip_new`;
CREATE TABLE `creature_initial_equip_new` (
  `creature_entry` mediumint unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `itemslot_1` mediumint unsigned NOT NULL DEFAULT '0',
  `itemslot_2` mediumint unsigned NOT NULL DEFAULT '0',
  `itemslot_3` mediumint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`creature_entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `creature_initial_equip`.`creature_entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `creature_initial_equip`.`itemslot_1`, `creature_initial_equip`.`itemslot_2`, `creature_initial_equip`.`itemslot_3`
FROM `creature_initial_equip` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `creature_entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `creature_entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `creature_initial_equip` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `creature_entry`, `e`) `newest`
ON `newest`.`creature_entry` = `creature_initial_equip`.`creature_entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `creature_initial_equip` TO `creature_initial_equip_old`, `creature_initial_equip_new` TO `creature_initial_equip`;
DROP TABLE `creature_initial_equip_old`;
DROP TABLE IF EXISTS `creature_properties_new`;
CREATE TABLE `creature_properties_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `killcredit1` int DEFAULT '0',
  `killcredit2` int DEFAULT '0',
  `male_displayid` int DEFAULT '0',
  `female_displayid` int DEFAULT '0',
  `male_displayid2` int DEFAULT '0',
  `female_displayid2` int DEFAULT '0',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `subname` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `icon_name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `type_flags` int unsigned NOT NULL DEFAULT '0',
  `type` int DEFAULT '0',
  `family` int DEFAULT '0',
  `rank` int DEFAULT '0',
  `encounter` int DEFAULT '0',
  `base_attack_mod` float DEFAULT NULL,
  `range_attack_mod` float DEFAULT NULL,
  `leader` tinyint DEFAULT '0',
  `minlevel` int unsigned NOT NULL,
  `maxlevel` int unsigned NOT NULL,
  `faction` int unsigned NOT NULL DEFAULT '0',
  `minhealth` int unsigned NOT NULL,
  `maxhealth` int unsigned NOT NULL,
  `mana` int unsigned NOT NULL DEFAULT '0',
  `scale` float NOT NULL DEFAULT '0',
  `npcflags` int unsigned NOT NULL DEFAULT '0',
  `attacktime` int unsigned NOT NULL DEFAULT '0',
  `attack_school` tinyint DEFAULT NULL,
  `mindamage` float NOT NULL DEFAULT '0',
  `maxdamage` float NOT NULL DEFAULT '0',
  `can_ranged` int unsigned NOT NULL DEFAULT '0',
  `rangedattacktime` int unsigned NOT NULL DEFAULT '0',
  `rangedmindamage` float unsigned NOT NULL DEFAULT '0',
  `rangedmaxdamage` float unsigned NOT NULL DEFAULT '0',
  `respawntime` int unsigned NOT NULL DEFAULT '0',
  `armor` mediumint unsigned NOT NULL DEFAULT '0',
  `resistance1` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'Holy',
  `resistance2` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'Fire',
  `resistance3` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'Nature',
  `resistance4` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'Frost',
  `resistance5` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'Shadow',
  `resistance6` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'Arcane',
  `combat_reach` float NOT NULL DEFAULT '1',
  `bounding_radius` float NOT NULL DEFAULT '1',
  `auras` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `boss` int unsigned NOT NULL DEFAULT '0',
  `money` int NOT NULL DEFAULT '0',
  `isTriggerNpc` smallint unsigned NOT NULL DEFAULT '0',
  `walk_speed` float NOT NULL DEFAULT '2.5',
  `run_speed` float NOT NULL DEFAULT '8',
  `fly_speed` float NOT NULL DEFAULT '14',
  `extra_a9_flags` int NOT NULL DEFAULT '0',
  `spell1` int unsigned NOT NULL DEFAULT '0',
  `spell2` int unsigned NOT NULL DEFAULT '0',
  `spell3` int unsigned NOT NULL DEFAULT '0',
  `spell4` int unsigned NOT NULL DEFAULT '0',
  `spell5` int unsigned NOT NULL DEFAULT '0',
  `spell6` int unsigned NOT NULL DEFAULT '0',
  `spell7` int unsigned NOT NULL DEFAULT '0',
  `spell8` int unsigned NOT NULL DEFAULT '0',
  `spell_flags` int NOT NULL DEFAULT '0',
  `modImmunities` int unsigned NOT NULL DEFAULT '0',
  `isTrainingDummy` int unsigned NOT NULL DEFAULT '0',
  `guardtype` int unsigned NOT NULL DEFAULT '0',
  `summonguard` int unsigned NOT NULL DEFAULT '0',
  `spelldataid` int unsigned NOT NULL DEFAULT '0',
  `vehicleid` int unsigned NOT NULL DEFAULT '0',
  `rooted` int unsigned NOT NULL DEFAULT '0',
  `questitem1` int DEFAULT '0',
  `questitem2` int DEFAULT '0',
  `questitem3` int DEFAULT '0',
  `questitem4` int DEFAULT '0',
  `questitem5` int DEFAULT '0',
  `questitem6` int DEFAULT '0',
  `waypointid` int DEFAULT '0',
  `gossipId` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`),
  UNIQUE KEY `unique_index` (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Creature System'
SELECT `creature_properties`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `creature_properties`.`killcredit1`, `creature_properties`.`killcredit2`, `creature_properties`.`male_displayid`, `creature_properties`.`female_displayid`, `creature_properties`.`male_displayid2`, `creature_properties`.`female_displayid2`, `creature_properties`.`name`, `creature_properties`.`subname`, `creature_properties`.`icon_name`, `creature_properties`.`type_flags`, `creature_properties`.`type`, `creature_properties`.`family`, `creature_properties`.`rank`, `creature_properties`.`encounter`, `creature_properties`.`base_attack_mod`, `creature_properties`.`range_attack_mod`, `creature_properties`.`leader`, `creature_properties`.`minlevel`, `creature_properties`.`maxlevel`, `creature_properties`.`faction`, `creature_properties`.`minhealth`, `creature_properties`.`maxhealth`, `creature_properties`.`mana`, `creature_properties`.`scale`, `creature_properties`.`npcflags`, `creature_properties`.`attacktime`, `creature_properties`.`attack_school`, `creature_properties`.`mindamage`, `creature_properties`.`maxdamage`, `creature_properties`.`can_ranged`, `creature_properties`.`rangedattacktime`, `creature_properties`.`rangedmindamage`, `creature_properties`.`rangedmaxdamage`, `creature_properties`.`respawntime`, `creature_properties`.`armor`, `creature_properties`.`resistance1`, `creature_properties`.`resistance2`, `creature_properties`.`resistance3`, `creature_properties`.`resistance4`, `creature_properties`.`resistance5`, `creature_properties`.`resistance6`, `creature_properties`.`combat_reach`, `creature_properties`.`bounding_radius`, `creature_properties`.`auras`, `creature_properties`.`boss`, `creature_properties`.`money`, `creature_properties`.`isTriggerNpc`, `creature_properties`.`walk_speed`, `creature_properties`.`run_speed`, `creature_properties`.`fly_speed`, `creature_properties`.`extra_a9_flags`, `creature_properties`.`spell1`, `creature_properties`.`spell2`, `creature_properties`.`spell3`, `creature_properties`.`spell4`, `creature_properties`.`spell5`, `creature_properties`.`spell6`, `creature_properties`.`spell7`, `creature_properties`.`spell8`, `creature_properties`.`spell_flags`, `creature_properties`.`modImmunities`, `creature_properties`.`isTrainingDummy`, `creature_properties`.`guardtype`, `creature_properties`.`summonguard`, `creature_properties`.`spelldataid`, `creature_properties`.`vehicleid`, `creature_properties`.`rooted`, `creature_properties`.`questitem1`, `creature_properties`.`questitem2`, `creature_properties`.`questitem3`, `creature_properties`.`questitem4`, `creature_properties`.`questitem5`, `creature_properties`.`questitem6`, `creature_properties`.`waypointid`, `creature_properties`.`gossipId`
FROM `creature_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `creature_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `creature_properties`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `creature_properties` TO `creature_properties_old`, `creature_properties_new` TO `creature_properties`;
DROP TABLE `creature_properties_old`;
DROP TABLE IF EXISTS `creature_properties_movement_new`;
CREATE TABLE `creature_properties_movement_new` (
  `CreatureId` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `Ground` tinyint unsigned DEFAULT NULL,
  `Swim` tinyint unsigned DEFAULT NULL,
  `Flight` tinyint unsigned DEFAULT NULL,
  `Rooted` tinyint unsigned DEFAULT NULL,
  `Chase` tinyint unsigned DEFAULT NULL,
  `Random` tinyint unsigned DEFAULT NULL,
  `InteractionPauseTimer` int unsigned DEFAULT NULL COMMENT 'Time (in milliseconds) during which creature will not move after interaction with player',
  PRIMARY KEY (`CreatureId`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3
SELECT `creature_properties_movement`.`CreatureId`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `creature_properties_movement`.`Ground`, `creature_properties_movement`.`Swim`, `creature_properties_movement`.`Flight`, `creature_properties_movement`.`Rooted`, `creature_properties_movement`.`Chase`, `creature_properties_movement`.`Random`, `creature_properties_movement`.`InteractionPauseTimer`
FROM `creature_properties_movement` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `CreatureId`, `e`, MAX(`b`) AS `b` FROM (SELECT `CreatureId`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `creature_properties_movement` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `CreatureId`, `e`) `newest`
ON `newest`.`CreatureId` = `creature_properties_movement`.`CreatureId` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `creature_properties_movement` TO `creature_properties_movement_old`, `creature_properties_movement_new` TO `creature_properties_movement`;
DROP TABLE `creature_properties_movement_old`;
DROP TABLE IF EXISTS `creature_quest_finisher_new`;
CREATE TABLE `creature_quest_finisher_new` (
  `id` int unsigned NOT NULL DEFAULT '0',
  `quest` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`quest`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`quest`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=FIXED COMMENT='Creature System'
SELECT `id`, `quest`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `creature_quest_finisher` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `creature_quest_finisher` TO `creature_quest_finisher_old`, `creature_quest_finisher_new` TO `creature_quest_finisher`;
DROP TABLE `creature_quest_finisher_old`;
DROP TABLE IF EXISTS `creature_quest_starter_new`;
CREATE TABLE `creature_quest_starter_new` (
  `id` int unsigned NOT NULL DEFAULT '0',
  `quest` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`quest`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`quest`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=FIXED COMMENT='Creature System'
SELECT `id`, `quest`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `creature_quest_starter` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `creature_quest_starter` TO `creature_quest_starter_old`, `creature_quest_starter_new` TO `creature_quest_starter`;
DROP TABLE `creature_quest_starter_old`;
DROP TABLE IF EXISTS `creature_spawns_new`;
CREATE TABLE `creature_spawns_new` (
  `id` int unsigned NOT NULL AUTO_INCREMENT,
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `entry` mediumint unsigned NOT NULL,
  `map` smallint unsigned NOT NULL,
  `position_x` float NOT NULL,
  `position_y` float NOT NULL,
  `position_z` float NOT NULL,
  `orientation` float NOT NULL,
  `movetype` tinyint unsigned NOT NULL DEFAULT '0',
  `displayid` mediumint unsigned NOT NULL DEFAULT '0',
  `faction` mediumint unsigned NOT NULL DEFAULT '14',
  `flags` int unsigned NOT NULL DEFAULT '0',
  `pvp_flagged` tinyint unsigned NOT NULL DEFAULT '0',
  `bytes0` int unsigned NOT NULL DEFAULT '0',
  `emote_state` smallint unsigned NOT NULL DEFAULT '0',
  `npc_respawn_link` int unsigned NOT NULL DEFAULT '0',
  `channel_spell` int unsigned NOT NULL DEFAULT '0',
  `channel_target_sqlid` int unsigned NOT NULL DEFAULT '0',
  `channel_target_sqlid_creature` int unsigned NOT NULL DEFAULT '0',
  `standstate` tinyint unsigned NOT NULL DEFAULT '0',
  `death_state` tinyint unsigned NOT NULL DEFAULT '0',
  `mountdisplayid` int unsigned NOT NULL DEFAULT '0',
  `sheath_state` tinyint unsigned NOT NULL DEFAULT '0',
  `slot1item` int unsigned NOT NULL DEFAULT '0',
  `slot2item` int unsigned NOT NULL DEFAULT '0',
  `slot3item` int unsigned NOT NULL DEFAULT '0',
  `CanFly` smallint unsigned NOT NULL DEFAULT '0',
  `phase` int unsigned NOT NULL DEFAULT '1' COMMENT 'Phase mask',
  `event_entry` int NOT NULL DEFAULT '0',
  `wander_distance` int NOT NULL DEFAULT '20',
  `waypoint_group` int NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`min_expansion`,`timeline_mask`),
  KEY `entry` (`entry`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Spawn System'
SELECT `id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `entry`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `movetype`, `displayid`, `faction`, `flags`, `pvp_flagged`, `bytes0`, `emote_state`, `npc_respawn_link`, `channel_spell`, `channel_target_sqlid`, `channel_target_sqlid_creature`, `standstate`, `death_state`, `mountdisplayid`, `sheath_state`, `slot1item`, `slot2item`, `slot3item`, `CanFly`, `phase`, `event_entry`, `wander_distance`, `waypoint_group`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `creature_spawns` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `creature_spawns` TO `creature_spawns_old`, `creature_spawns_new` TO `creature_spawns`;
DROP TABLE `creature_spawns_old`;
DROP TABLE IF EXISTS `gameevent_properties_new`;
CREATE TABLE `gameevent_properties_new` (
  `entry` tinyint unsigned NOT NULL COMMENT 'Entry of the game event',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `start_time` timestamp NULL DEFAULT NULL COMMENT 'Absolute start date, the event will never start before',
  `end_time` timestamp NULL DEFAULT NULL COMMENT 'Absolute end date, the event will never start afler',
  `occurence` bigint unsigned NOT NULL DEFAULT '5184000' COMMENT 'Delay in minutes between occurences of the event',
  `length` bigint unsigned NOT NULL DEFAULT '2592000' COMMENT 'Length in minutes of the event',
  `holiday` mediumint unsigned NOT NULL DEFAULT '0' COMMENT 'Client side holiday id',
  `description` varchar(255) DEFAULT NULL COMMENT 'Description of the event displayed in console',
  `world_event` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 if normal event, 1 if world event',
  `announce` tinyint unsigned DEFAULT '2' COMMENT '0 dont announce, 1 announce, 2 value from config',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`entry`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique` (`entry`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3
SELECT `entry`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, IF(UNIX_TIMESTAMP(`start_time`) = 0, NULL, `start_time`) AS `start_time`, IF(UNIX_TIMESTAMP(`end_time`) = 0, NULL, `end_time`) AS `end_time`, `occurence`, `length`, `holiday`, `description`, `world_event`, `announce`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `gameevent_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
ALTER TABLE `gameevent_properties_new` MODIFY `start_time` timestamp NULL DEFAULT NULL COMMENT 'Absolute start date, the event will never start before', MODIFY `end_time` timestamp NULL DEFAULT NULL COMMENT 'Absolute end date, the event will never start afler';
RENAME TABLE `gameevent_properties` TO `gameevent_properties_old`, `gameevent_properties_new` TO `gameevent_properties`;
DROP TABLE `gameevent_properties_old`;
DROP TABLE IF EXISTS `gameobject_properties_new`;
CREATE TABLE `gameobject_properties_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `type` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'Type of this go. Fill in all necessary parameters',
  `display_id` mediumint unsigned NOT NULL DEFAULT '0' COMMENT 'Go visible display id',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `category_name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `cast_bar_text` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `UnkStr` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `parameter_0` int DEFAULT NULL,
  `parameter_1` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_2` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_3` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_4` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_5` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_6` int DEFAULT NULL,
  `parameter_7` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_8` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_9` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_10` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_11` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_12` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_13` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_14` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_15` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_16` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_17` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_18` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_19` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_20` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_21` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_22` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_23` int unsigned NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_24` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_25` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_26` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_27` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_28` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_29` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_30` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_31` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `parameter_32` int NOT NULL DEFAULT '0' COMMENT 'Parameter for type',
  `size` float unsigned NOT NULL DEFAULT '1' COMMENT 'Default size for this gameobject',
  `QuestItem1` int unsigned NOT NULL DEFAULT '0',
  `QuestItem2` int unsigned NOT NULL DEFAULT '0',
  `QuestItem3` int unsigned NOT NULL DEFAULT '0',
  `QuestItem4` int unsigned NOT NULL DEFAULT '0',
  `QuestItem5` int unsigned NOT NULL DEFAULT '0',
  `QuestItem6` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`),
  UNIQUE KEY `unique_index` (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Gameobject System'
SELECT `gameobject_properties`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `gameobject_properties`.`type`, `gameobject_properties`.`display_id`, `gameobject_properties`.`name`, `gameobject_properties`.`category_name`, `gameobject_properties`.`cast_bar_text`, `gameobject_properties`.`UnkStr`, `gameobject_properties`.`parameter_0`, `gameobject_properties`.`parameter_1`, `gameobject_properties`.`parameter_2`, `gameobject_properties`.`parameter_3`, `gameobject_properties`.`parameter_4`, `gameobject_properties`.`parameter_5`, `gameobject_properties`.`parameter_6`, `gameobject_properties`.`parameter_7`, `gameobject_properties`.`parameter_8`, `gameobject_properties`.`parameter_9`, `gameobject_properties`.`parameter_10`, `gameobject_properties`.`parameter_11`, `gameobject_properties`.`parameter_12`, `gameobject_properties`.`parameter_13`, `gameobject_properties`.`parameter_14`, `gameobject_properties`.`parameter_15`, `gameobject_properties`.`parameter_16`, `gameobject_properties`.`parameter_17`, `gameobject_properties`.`parameter_18`, `gameobject_properties`.`parameter_19`, `gameobject_properties`.`parameter_20`, `gameobject_properties`.`parameter_21`, `gameobject_properties`.`parameter_22`, `gameobject_properties`.`parameter_23`, `gameobject_properties`.`parameter_24`, `gameobject_properties`.`parameter_25`, `gameobject_properties`.`parameter_26`, `gameobject_properties`.`parameter_27`, `gameobject_properties`.`parameter_28`, `gameobject_properties`.`parameter_29`, `gameobject_properties`.`parameter_30`, `gameobject_properties`.`parameter_31`, `gameobject_properties`.`parameter_32`, `gameobject_properties`.`size`, `gameobject_properties`.`QuestItem1`, `gameobject_properties`.`QuestItem2`, `gameobject_properties`.`QuestItem3`, `gameobject_properties`.`QuestItem4`, `gameobject_properties`.`QuestItem5`, `gameobject_properties`.`QuestItem6`
FROM `gameobject_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `gameobject_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `gameobject_properties`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `gameobject_properties` TO `gameobject_properties_old`, `gameobject_properties_new` TO `gameobject_properties`;
DROP TABLE `gameobject_properties_old`;
DROP TABLE IF EXISTS `gameobject_quest_finisher_new`;
CREATE TABLE `gameobject_quest_finisher_new` (
  `id` int unsigned NOT NULL DEFAULT '0',
  `quest` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`quest`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`quest`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Quest System'
SELECT `id`, `quest`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `gameobject_quest_finisher` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `gameobject_quest_finisher` TO `gameobject_quest_finisher_old`, `gameobject_quest_finisher_new` TO `gameobject_quest_finisher`;
DROP TABLE `gameobject_quest_finisher_old`;
DROP TABLE IF EXISTS `gameobject_quest_starter_new`;
CREATE TABLE `gameobject_quest_starter_new` (
  `id` int unsigned NOT NULL DEFAULT '0',
  `quest` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`quest`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`quest`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Quest System'
SELECT `id`, `quest`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `gameobject_quest_starter` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `gameobject_quest_starter` TO `gameobject_quest_starter_old`, `gameobject_quest_starter_new` TO `gameobject_quest_starter`;
DROP TABLE `gameobject_quest_starter_old`;
DROP TABLE IF EXISTS `gameobject_spawns_new`;
CREATE TABLE `gameobject_spawns_new` (
  `id` int unsigned NOT NULL AUTO_INCREMENT COMMENT 'Unique Spawn Identifier',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `entry` int unsigned NOT NULL DEFAULT '0' COMMENT 'Gameobject Identifier',
  `map` int unsigned NOT NULL DEFAULT '0' COMMENT 'Map Identifier',
  `phase` int unsigned NOT NULL DEFAULT '1' COMMENT 'Phase mask',
  `position_x` float NOT NULL DEFAULT '0',
  `position_y` float NOT NULL DEFAULT '0',
  `position_z` float NOT NULL DEFAULT '0',
  `orientation` float NOT NULL DEFAULT '0',
  `rotation0` float NOT NULL DEFAULT '0',
  `rotation1` float NOT NULL DEFAULT '0',
  `rotation2` float NOT NULL DEFAULT '0',
  `rotation3` float NOT NULL DEFAULT '0',
  `spawntimesecs` int NOT NULL DEFAULT '0',
  `state` int unsigned NOT NULL DEFAULT '0',
  `event_entry` int NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`min_expansion`,`timeline_mask`),
  KEY `Entry` (`entry`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Spawn System'
SELECT `id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `gameobject_spawns` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `gameobject_spawns` TO `gameobject_spawns_old`, `gameobject_spawns_new` TO `gameobject_spawns`;
DROP TABLE `gameobject_spawns_old`;
DROP TABLE IF EXISTS `gameobject_spawns_extra_new`;
CREATE TABLE `gameobject_spawns_extra_new` (
  `id` int unsigned NOT NULL AUTO_INCREMENT COMMENT 'Unique Spawn Identifier',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `parent_rotation0` float NOT NULL DEFAULT '0',
  `parent_rotation1` float NOT NULL DEFAULT '0',
  `parent_rotation2` float NOT NULL DEFAULT '0',
  `parent_rotation3` float NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Spawn System'
SELECT `id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `parent_rotation0`, `parent_rotation1`, `parent_rotation2`, `parent_rotation3`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `gameobject_spawns_extra` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `gameobject_spawns_extra` TO `gameobject_spawns_extra_old`, `gameobject_spawns_extra_new` TO `gameobject_spawns_extra`;
DROP TABLE `gameobject_spawns_extra_old`;
DROP TABLE IF EXISTS `gameobject_spawns_overrides_new`;
CREATE TABLE `gameobject_spawns_overrides_new` (
  `id` int unsigned NOT NULL AUTO_INCREMENT COMMENT 'Unique Spawn Identifier',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `scale` float unsigned NOT NULL DEFAULT '1',
  `faction` int unsigned NOT NULL DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`) USING BTREE
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Spawn System'
SELECT `id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `scale`, `faction`, `flags`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `gameobject_spawns_overrides` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `gameobject_spawns_overrides` TO `gameobject_spawns_overrides_old`, `gameobject_spawns_overrides_new` TO `gameobject_spawns_overrides`;
DROP TABLE `gameobject_spawns_overrides_old`;
DROP TABLE IF EXISTS `graveyards_new`;
CREATE TABLE `graveyards_new` (
  `id` int unsigned NOT NULL,
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `position_x` float NOT NULL DEFAULT '0',
  `position_y` float NOT NULL DEFAULT '0',
  `position_z` float NOT NULL DEFAULT '0',
  `orientation` float NOT NULL DEFAULT '0',
  `zoneid` tinyint unsigned NOT NULL,
  `adjacentzoneid` tinyint unsigned NOT NULL,
  `mapid` smallint unsigned NOT NULL,
  `faction` enum('0','1','3') CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  PRIMARY KEY (`id`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Graveyard System'
SELECT `graveyards`.`id`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `graveyards`.`position_x`, `graveyards`.`position_y`, `graveyards`.`position_z`, `graveyards`.`orientation`, `graveyards`.`zoneid`, `graveyards`.`adjacentzoneid`, `graveyards`.`mapid`, `graveyards`.`faction`, `graveyards`.`name`
FROM `graveyards` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `id`, `e`, MAX(`b`) AS `b` FROM (SELECT `id`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `graveyards` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `id`, `e`) `newest`
ON `newest`.`id` = `graveyards`.`id` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `graveyards` TO `graveyards_old`, `graveyards_new` TO `graveyards`;
DROP TABLE `graveyards_old`;
DROP TABLE IF EXISTS `item_properties_new`;
CREATE TABLE `item_properties_new` (
  `entry` mediumint unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `class` tinyint unsigned NOT NULL DEFAULT '0',
  `subclass` tinyint unsigned NOT NULL DEFAULT '0',
  `field4` int NOT NULL DEFAULT '-1',
  `name1` varchar(255) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `displayid` mediumint unsigned NOT NULL DEFAULT '0',
  `quality` tinyint unsigned NOT NULL DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  `flags2` int unsigned NOT NULL DEFAULT '0',
  `buyprice` int unsigned NOT NULL DEFAULT '0',
  `sellprice` int unsigned NOT NULL DEFAULT '0',
  `inventorytype` tinyint unsigned NOT NULL DEFAULT '0',
  `allowableclass` int NOT NULL DEFAULT '-1',
  `allowablerace` int NOT NULL DEFAULT '-1',
  `itemlevel` smallint unsigned NOT NULL DEFAULT '0',
  `requiredlevel` tinyint unsigned NOT NULL DEFAULT '0',
  `RequiredSkill` smallint unsigned NOT NULL DEFAULT '0',
  `RequiredSkillRank` smallint unsigned NOT NULL DEFAULT '0',
  `RequiredSpell` mediumint unsigned NOT NULL DEFAULT '0',
  `RequiredPlayerRank1` mediumint unsigned NOT NULL DEFAULT '0',
  `RequiredPlayerRank2` mediumint unsigned NOT NULL DEFAULT '0',
  `RequiredFaction` smallint unsigned NOT NULL DEFAULT '0',
  `RequiredFactionStanding` smallint unsigned NOT NULL DEFAULT '0',
  `Unique` int NOT NULL DEFAULT '1',
  `maxcount` int NOT NULL DEFAULT '0',
  `ContainerSlots` tinyint unsigned NOT NULL DEFAULT '0',
  `ScaledStatsDistributionId` smallint NOT NULL DEFAULT '0',
  `ScaledStatsDistributionFlags` int unsigned NOT NULL DEFAULT '0',
  `dmg_min1` float NOT NULL DEFAULT '0',
  `dmg_max1` float NOT NULL DEFAULT '0',
  `dmg_type1` tinyint unsigned NOT NULL DEFAULT '0',
  `dmg_min2` float NOT NULL DEFAULT '0',
  `dmg_max2` float NOT NULL DEFAULT '0',
  `dmg_type2` tinyint unsigned NOT NULL DEFAULT '0',
  `armor` smallint unsigned NOT NULL DEFAULT '0',
  `delay` smallint unsigned NOT NULL DEFAULT '1000',
  `ammo_type` tinyint unsigned NOT NULL DEFAULT '0',
  `range` float NOT NULL DEFAULT '0',
  `bonding` tinyint unsigned NOT NULL DEFAULT '0',
  `description` varchar(255) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `page_id` mediumint unsigned NOT NULL DEFAULT '0',
  `page_language` tinyint unsigned NOT NULL DEFAULT '0',
  `page_material` tinyint unsigned NOT NULL DEFAULT '0',
  `quest_id` mediumint unsigned NOT NULL DEFAULT '0',
  `lock_id` mediumint unsigned NOT NULL DEFAULT '0',
  `lock_material` tinyint NOT NULL DEFAULT '0',
  `sheathID` tinyint unsigned NOT NULL DEFAULT '0',
  `randomprop` mediumint NOT NULL DEFAULT '0',
  `randomsuffix` mediumint unsigned NOT NULL DEFAULT '0',
  `block` mediumint unsigned NOT NULL DEFAULT '0',
  `itemset` int NOT NULL DEFAULT '0',
  `MaxDurability` smallint unsigned NOT NULL DEFAULT '0',
  `ZoneNameID` mediumint unsigned NOT NULL DEFAULT '0',
  `mapid` smallint NOT NULL DEFAULT '0',
  `bagfamily` mediumint NOT NULL DEFAULT '0',
  `TotemCategory` mediumint NOT NULL DEFAULT '0',
  `socket_color_1` tinyint NOT NULL DEFAULT '0',
  `unk201_3` mediumint NOT NULL DEFAULT '0',
  `socket_color_2` tinyint NOT NULL DEFAULT '0',
  `unk201_5` mediumint NOT NULL DEFAULT '0',
  `socket_color_3` tinyint NOT NULL DEFAULT '0',
  `unk201_7` mediumint NOT NULL DEFAULT '0',
  `socket_bonus` mediumint NOT NULL DEFAULT '0',
  `GemProperties` mediumint NOT NULL DEFAULT '0',
  `ReqDisenchantSkill` smallint NOT NULL DEFAULT '-1',
  `ArmorDamageModifier` float NOT NULL DEFAULT '0',
  `existingduration` int NOT NULL DEFAULT '0',
  `ItemLimitCategoryId` smallint NOT NULL DEFAULT '0',
  `HolidayId` int unsigned NOT NULL DEFAULT '0',
  `food_type` smallint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`),
  UNIQUE KEY `unique_index` (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=FIXED COMMENT='Item System'
SELECT `item_properties`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `item_properties`.`class`, `item_properties`.`subclass`, `item_properties`.`field4`, `item_properties`.`name1`, `item_properties`.`displayid`, `item_properties`.`quality`, `item_properties`.`flags`, `item_properties`.`flags2`, `item_properties`.`buyprice`, `item_properties`.`sellprice`, `item_properties`.`inventorytype`, `item_properties`.`allowableclass`, `item_properties`.`allowablerace`, `item_properties`.`itemlevel`, `item_properties`.`requiredlevel`, `item_properties`.`RequiredSkill`, `item_properties`.`RequiredSkillRank`, `item_properties`.`RequiredSpell`, `item_properties`.`RequiredPlayerRank1`, `item_properties`.`RequiredPlayerRank2`, `item_properties`.`RequiredFaction`, `item_properties`.`RequiredFactionStanding`, `item_properties`.`Unique`, `item_properties`.`maxcount`, `item_properties`.`ContainerSlots`, `item_properties`.`ScaledStatsDistributionId`, `item_properties`.`ScaledStatsDistributionFlags`, `item_properties`.`dmg_min1`, `item_properties`.`dmg_max1`, `item_properties`.`dmg_type1`, `item_properties`.`dmg_min2`, `item_properties`.`dmg_max2`, `item_properties`.`dmg_type2`, `item_properties`.`armor`, `item_properties`.`delay`, `item_properties`.`ammo_type`, `item_properties`.`range`, `item_properties`.`bonding`, `item_properties`.`description`, `item_properties`.`page_id`, `item_properties`.`page_language`, `item_properties`.`page_material`, `item_properties`.`quest_id`, `item_properties`.`lock_id`, `item_properties`.`lock_material`, `item_properties`.`sheathID`, `item_properties`.`randomprop`, `item_properties`.`randomsuffix`, `item_properties`.`block`, `item_properties`.`itemset`, `item_properties`.`MaxDurability`, `item_properties`.`ZoneNameID`, `item_properties`.`mapid`, `item_properties`.`bagfamily`, `item_properties`.`TotemCategory`, `item_properties`.`socket_color_1`, `item_properties`.`unk201_3`, `item_properties`.`socket_color_2`, `item_properties`.`unk201_5`, `item_properties`.`socket_color_3`, `item_properties`.`unk201_7`, `item_properties`.`socket_bonus`, `item_properties`.`GemProperties`, `item_properties`.`ReqDisenchantSkill`, `item_properties`.`ArmorDamageModifier`, `item_properties`.`existingduration`, `item_properties`.`ItemLimitCategoryId`, `item_properties`.`HolidayId`, `item_properties`.`food_type`
FROM `item_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `item_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `item_properties`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `item_properties` TO `item_properties_old`, `item_properties_new` TO `item_properties`;
DROP TABLE `item_properties_old`;
DROP TABLE IF EXISTS `item_properties_display_new`;
CREATE TABLE `item_properties_display_new` (
  `entry` int unsigned NOT NULL COMMENT 'item entry',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `displayid` int unsigned NOT NULL DEFAULT '0' COMMENT 'ItemDisplayInfo id of the client',
  `inventorytype` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'inventory type of the client',
  PRIMARY KEY (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Item System'
SELECT `item_properties_display`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `item_properties_display`.`displayid`, `item_properties_display`.`inventorytype`
FROM `item_properties_display` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `item_properties_display` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `item_properties_display`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `item_properties_display` TO `item_properties_display_old`, `item_properties_display_new` TO `item_properties_display`;
DROP TABLE `item_properties_display_old`;
DROP TABLE IF EXISTS `item_properties_spells_new`;
CREATE TABLE `item_properties_spells_new` (
  `entry` mediumint unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `spellid` mediumint NOT NULL DEFAULT '0',
  `spelltrigger` tinyint unsigned NOT NULL DEFAULT '0',
  `spellcharges` smallint NOT NULL DEFAULT '0',
  `spellcooldown` int NOT NULL DEFAULT '-1',
  `spellcategory` smallint unsigned NOT NULL DEFAULT '0',
  `spellcategorycooldown` int NOT NULL DEFAULT '-1',
  UNIQUE KEY `item_properties_spells_entry_IDX` (`entry`,`expansion`,`spellid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `item_properties_spells`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `item_properties_spells`.`spellid`, `item_properties_spells`.`spelltrigger`, `item_properties_spells`.`spellcharges`, `item_properties_spells`.`spellcooldown`, `item_properties_spells`.`spellcategory`, `item_properties_spells`.`spellcategorycooldown`
FROM `item_properties_spells` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `item_properties_spells` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `item_properties_spells`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `item_properties_spells` TO `item_properties_spells_old`, `item_properties_spells_new` TO `item_properties_spells`;
DROP TABLE `item_properties_spells_old`;
DROP TABLE IF EXISTS `item_properties_stats_new`;
CREATE TABLE `item_properties_stats_new` (
  `entry` mediumint unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `type` tinyint unsigned NOT NULL DEFAULT '0',
  `value` smallint NOT NULL DEFAULT '0',
  UNIQUE KEY `item_properties_stats_entry_IDX` (`entry`,`expansion`,`type`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `item_properties_stats`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `item_properties_stats`.`type`, `item_properties_stats`.`value`
FROM `item_properties_stats` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `item_properties_stats` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `item_properties_stats`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `item_properties_stats` TO `item_properties_stats_old`, `item_properties_stats_new` TO `item_properties_stats`;
DROP TABLE `item_properties_stats_old`;
DROP TABLE IF EXISTS `locales_creature_new`;
CREATE TABLE `locales_creature_new` (
  `id` int unsigned NOT NULL,
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `language_code` varchar(5) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `subname` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  PRIMARY KEY (`id`,`expansion`,`language_code`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `locales_creature`.`id`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `locales_creature`.`language_code`, `locales_creature`.`name`, `locales_creature`.`subname`
FROM `locales_creature` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `id`, `e`, MAX(`b`) AS `b` FROM (SELECT `id`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `locales_creature` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `id`, `e`) `newest`
ON `newest`.`id` = `locales_creature`.`id` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `locales_creature` TO `locales_creature_old`, `locales_creature_new` TO `locales_creature`;
DROP TABLE `locales_creature_old`;
DROP TABLE IF EXISTS `loot_creatures_new`;
CREATE TABLE `loot_creatures_new` (
  `entryid` int unsigned NOT NULL COMMENT 'creature entry',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'client difficulty id, 0 = all',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `groupid` int unsigned NOT NULL DEFAULT '0' COMMENT 'loot_groups link, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  `is_currency` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = itemid is a currency',
  PRIMARY KEY (`entryid`,`expansion`,`difficulty`,`itemid`,`groupid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_creatures`.`entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_creatures`.`difficulty`, `loot_creatures`.`itemid`, `loot_creatures`.`groupid`, `loot_creatures`.`chance`, `loot_creatures`.`groupindex`, `loot_creatures`.`mincount`, `loot_creatures`.`maxcount`, `loot_creatures`.`is_currency`
FROM `loot_creatures` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entryid`, `e`, MAX(`b`) AS `b` FROM (SELECT `entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_creatures` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entryid`, `e`) `newest`
ON `newest`.`entryid` = `loot_creatures`.`entryid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_creatures` TO `loot_creatures_old`, `loot_creatures_new` TO `loot_creatures`;
DROP TABLE `loot_creatures_old`;
DROP TABLE IF EXISTS `loot_fishing_new`;
CREATE TABLE `loot_fishing_new` (
  `entryid` int unsigned NOT NULL COMMENT 'zone or area id',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'client difficulty id, 0 = all',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `groupid` int unsigned NOT NULL DEFAULT '0' COMMENT 'loot_groups link, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  `is_currency` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = itemid is a currency',
  PRIMARY KEY (`entryid`,`expansion`,`difficulty`,`itemid`,`groupid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_fishing`.`entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_fishing`.`difficulty`, `loot_fishing`.`itemid`, `loot_fishing`.`groupid`, `loot_fishing`.`chance`, `loot_fishing`.`groupindex`, `loot_fishing`.`mincount`, `loot_fishing`.`maxcount`, `loot_fishing`.`is_currency`
FROM `loot_fishing` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entryid`, `e`, MAX(`b`) AS `b` FROM (SELECT `entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_fishing` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entryid`, `e`) `newest`
ON `newest`.`entryid` = `loot_fishing`.`entryid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_fishing` TO `loot_fishing_old`, `loot_fishing_new` TO `loot_fishing`;
DROP TABLE `loot_fishing_old`;
DROP TABLE IF EXISTS `loot_gameobjects_new`;
CREATE TABLE `loot_gameobjects_new` (
  `entryid` int unsigned NOT NULL COMMENT 'gameobject loot id (parameter_1)',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'client difficulty id, 0 = all',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `groupid` int unsigned NOT NULL DEFAULT '0' COMMENT 'loot_groups link, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  `is_currency` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = itemid is a currency',
  PRIMARY KEY (`entryid`,`expansion`,`difficulty`,`itemid`,`groupid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_gameobjects`.`entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_gameobjects`.`difficulty`, `loot_gameobjects`.`itemid`, `loot_gameobjects`.`groupid`, `loot_gameobjects`.`chance`, `loot_gameobjects`.`groupindex`, `loot_gameobjects`.`mincount`, `loot_gameobjects`.`maxcount`, `loot_gameobjects`.`is_currency`
FROM `loot_gameobjects` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entryid`, `e`, MAX(`b`) AS `b` FROM (SELECT `entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_gameobjects` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entryid`, `e`) `newest`
ON `newest`.`entryid` = `loot_gameobjects`.`entryid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_gameobjects` TO `loot_gameobjects_old`, `loot_gameobjects_new` TO `loot_gameobjects`;
DROP TABLE `loot_gameobjects_old`;
DROP TABLE IF EXISTS `loot_groups_new`;
CREATE TABLE `loot_groups_new` (
  `groupid` int unsigned NOT NULL COMMENT 'group id (disenchant groups: 900000 + id)',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `group_link` int unsigned NOT NULL DEFAULT '0' COMMENT 'nested group, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  PRIMARY KEY (`groupid`,`expansion`,`itemid`,`group_link`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_groups`.`groupid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_groups`.`itemid`, `loot_groups`.`group_link`, `loot_groups`.`chance`, `loot_groups`.`groupindex`, `loot_groups`.`mincount`, `loot_groups`.`maxcount`
FROM `loot_groups` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `groupid`, `e`, MAX(`b`) AS `b` FROM (SELECT `groupid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_groups` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `groupid`, `e`) `newest`
ON `newest`.`groupid` = `loot_groups`.`groupid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_groups` TO `loot_groups_old`, `loot_groups_new` TO `loot_groups`;
DROP TABLE `loot_groups_old`;
DROP TABLE IF EXISTS `loot_items_new`;
CREATE TABLE `loot_items_new` (
  `entryid` int unsigned NOT NULL COMMENT 'item entry',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'client difficulty id, 0 = all',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `groupid` int unsigned NOT NULL DEFAULT '0' COMMENT 'loot_groups link, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  `is_currency` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = itemid is a currency',
  PRIMARY KEY (`entryid`,`expansion`,`difficulty`,`itemid`,`groupid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_items`.`entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_items`.`difficulty`, `loot_items`.`itemid`, `loot_items`.`groupid`, `loot_items`.`chance`, `loot_items`.`groupindex`, `loot_items`.`mincount`, `loot_items`.`maxcount`, `loot_items`.`is_currency`
FROM `loot_items` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entryid`, `e`, MAX(`b`) AS `b` FROM (SELECT `entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_items` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entryid`, `e`) `newest`
ON `newest`.`entryid` = `loot_items`.`entryid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_items` TO `loot_items_old`, `loot_items_new` TO `loot_items`;
DROP TABLE `loot_items_old`;
DROP TABLE IF EXISTS `loot_pickpocketing_new`;
CREATE TABLE `loot_pickpocketing_new` (
  `entryid` int unsigned NOT NULL COMMENT 'creature entry',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'client difficulty id, 0 = all',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `groupid` int unsigned NOT NULL DEFAULT '0' COMMENT 'loot_groups link, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  `is_currency` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = itemid is a currency',
  PRIMARY KEY (`entryid`,`expansion`,`difficulty`,`itemid`,`groupid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_pickpocketing`.`entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_pickpocketing`.`difficulty`, `loot_pickpocketing`.`itemid`, `loot_pickpocketing`.`groupid`, `loot_pickpocketing`.`chance`, `loot_pickpocketing`.`groupindex`, `loot_pickpocketing`.`mincount`, `loot_pickpocketing`.`maxcount`, `loot_pickpocketing`.`is_currency`
FROM `loot_pickpocketing` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entryid`, `e`, MAX(`b`) AS `b` FROM (SELECT `entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_pickpocketing` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entryid`, `e`) `newest`
ON `newest`.`entryid` = `loot_pickpocketing`.`entryid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_pickpocketing` TO `loot_pickpocketing_old`, `loot_pickpocketing_new` TO `loot_pickpocketing`;
DROP TABLE `loot_pickpocketing_old`;
DROP TABLE IF EXISTS `loot_skinning_new`;
CREATE TABLE `loot_skinning_new` (
  `entryid` int unsigned NOT NULL COMMENT 'creature entry',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `difficulty` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'client difficulty id, 0 = all',
  `itemid` int unsigned NOT NULL DEFAULT '0' COMMENT 'item, 0 for a group link',
  `groupid` int unsigned NOT NULL DEFAULT '0' COMMENT 'loot_groups link, 0 for an item',
  `chance` float NOT NULL DEFAULT '0' COMMENT 'percent; in a group its share, 0 = rest shared',
  `groupindex` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = own roll, else one drop per index',
  `mincount` int unsigned NOT NULL DEFAULT '1' COMMENT 'minimum stack',
  `maxcount` int unsigned NOT NULL DEFAULT '1' COMMENT 'maximum stack, rolls for a group link',
  `is_currency` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = itemid is a currency',
  PRIMARY KEY (`entryid`,`expansion`,`difficulty`,`itemid`,`groupid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Loot System'
SELECT `loot_skinning`.`entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `loot_skinning`.`difficulty`, `loot_skinning`.`itemid`, `loot_skinning`.`groupid`, `loot_skinning`.`chance`, `loot_skinning`.`groupindex`, `loot_skinning`.`mincount`, `loot_skinning`.`maxcount`, `loot_skinning`.`is_currency`
FROM `loot_skinning` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entryid`, `e`, MAX(`b`) AS `b` FROM (SELECT `entryid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `loot_skinning` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entryid`, `e`) `newest`
ON `newest`.`entryid` = `loot_skinning`.`entryid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `loot_skinning` TO `loot_skinning_old`, `loot_skinning_new` TO `loot_skinning`;
DROP TABLE `loot_skinning_old`;
DROP TABLE IF EXISTS `npc_gossip_properties_new`;
CREATE TABLE `npc_gossip_properties_new` (
  `creatureid` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `textid` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`creatureid`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NPC System'
SELECT `npc_gossip_properties`.`creatureid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `npc_gossip_properties`.`textid`
FROM `npc_gossip_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `creatureid`, `e`, MAX(`b`) AS `b` FROM (SELECT `creatureid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `npc_gossip_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `creatureid`, `e`) `newest`
ON `newest`.`creatureid` = `npc_gossip_properties`.`creatureid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `npc_gossip_properties` TO `npc_gossip_properties_old`, `npc_gossip_properties_new` TO `npc_gossip_properties`;
DROP TABLE `npc_gossip_properties_old`;
DROP TABLE IF EXISTS `npc_gossip_texts_new`;
CREATE TABLE `npc_gossip_texts_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `prob0` float NOT NULL DEFAULT '0',
  `text0_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text0_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay0_0` int unsigned NOT NULL DEFAULT '0',
  `Emote0_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay0_1` int unsigned NOT NULL DEFAULT '0',
  `Emote0_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay0_2` int unsigned NOT NULL DEFAULT '0',
  `Emote0_2` int unsigned NOT NULL DEFAULT '0',
  `prob1` float NOT NULL DEFAULT '0',
  `text1_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text1_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay1_0` int unsigned NOT NULL DEFAULT '0',
  `Emote1_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay1_1` int unsigned NOT NULL DEFAULT '0',
  `Emote1_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay1_2` int unsigned NOT NULL DEFAULT '0',
  `Emote1_2` int unsigned NOT NULL DEFAULT '0',
  `prob2` float NOT NULL DEFAULT '0',
  `text2_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text2_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang2` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay2_0` int unsigned NOT NULL DEFAULT '0',
  `Emote2_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay2_1` int unsigned NOT NULL DEFAULT '0',
  `Emote2_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay2_2` int unsigned NOT NULL DEFAULT '0',
  `Emote2_2` int unsigned NOT NULL DEFAULT '0',
  `prob3` float NOT NULL DEFAULT '0',
  `text3_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text3_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang3` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay3_0` int unsigned NOT NULL DEFAULT '0',
  `Emote3_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay3_1` int unsigned NOT NULL DEFAULT '0',
  `Emote3_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay3_2` int unsigned NOT NULL DEFAULT '0',
  `Emote3_2` int unsigned NOT NULL DEFAULT '0',
  `prob4` float NOT NULL DEFAULT '0',
  `text4_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text4_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang4` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay4_0` int unsigned NOT NULL DEFAULT '0',
  `Emote4_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay4_1` int unsigned NOT NULL DEFAULT '0',
  `Emote4_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay4_2` int unsigned NOT NULL DEFAULT '0',
  `Emote4_2` int unsigned NOT NULL DEFAULT '0',
  `prob5` float NOT NULL DEFAULT '0',
  `text5_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text5_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang5` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay5_0` int unsigned NOT NULL DEFAULT '0',
  `Emote5_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay5_1` int unsigned NOT NULL DEFAULT '0',
  `Emote5_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay5_2` int unsigned NOT NULL DEFAULT '0',
  `Emote5_2` int unsigned NOT NULL DEFAULT '0',
  `prob6` float NOT NULL DEFAULT '0',
  `text6_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text6_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang6` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay6_0` int unsigned NOT NULL DEFAULT '0',
  `Emote6_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay6_1` int unsigned NOT NULL DEFAULT '0',
  `Emote6_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay6_2` int unsigned NOT NULL DEFAULT '0',
  `Emote6_2` int unsigned NOT NULL DEFAULT '0',
  `prob7` float NOT NULL DEFAULT '0',
  `text7_0` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `text7_1` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `lang7` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay7_0` int unsigned NOT NULL DEFAULT '0',
  `Emote7_0` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay7_1` int unsigned NOT NULL DEFAULT '0',
  `Emote7_1` int unsigned NOT NULL DEFAULT '0',
  `EmoteDelay7_2` int unsigned NOT NULL DEFAULT '0',
  `Emote7_2` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NPC System'
SELECT `npc_gossip_texts`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `npc_gossip_texts`.`prob0`, `npc_gossip_texts`.`text0_0`, `npc_gossip_texts`.`text0_1`, `npc_gossip_texts`.`lang0`, `npc_gossip_texts`.`EmoteDelay0_0`, `npc_gossip_texts`.`Emote0_0`, `npc_gossip_texts`.`EmoteDelay0_1`, `npc_gossip_texts`.`Emote0_1`, `npc_gossip_texts`.`EmoteDelay0_2`, `npc_gossip_texts`.`Emote0_2`, `npc_gossip_texts`.`prob1`, `npc_gossip_texts`.`text1_0`, `npc_gossip_texts`.`text1_1`, `npc_gossip_texts`.`lang1`, `npc_gossip_texts`.`EmoteDelay1_0`, `npc_gossip_texts`.`Emote1_0`, `npc_gossip_texts`.`EmoteDelay1_1`, `npc_gossip_texts`.`Emote1_1`, `npc_gossip_texts`.`EmoteDelay1_2`, `npc_gossip_texts`.`Emote1_2`, `npc_gossip_texts`.`prob2`, `npc_gossip_texts`.`text2_0`, `npc_gossip_texts`.`text2_1`, `npc_gossip_texts`.`lang2`, `npc_gossip_texts`.`EmoteDelay2_0`, `npc_gossip_texts`.`Emote2_0`, `npc_gossip_texts`.`EmoteDelay2_1`, `npc_gossip_texts`.`Emote2_1`, `npc_gossip_texts`.`EmoteDelay2_2`, `npc_gossip_texts`.`Emote2_2`, `npc_gossip_texts`.`prob3`, `npc_gossip_texts`.`text3_0`, `npc_gossip_texts`.`text3_1`, `npc_gossip_texts`.`lang3`, `npc_gossip_texts`.`EmoteDelay3_0`, `npc_gossip_texts`.`Emote3_0`, `npc_gossip_texts`.`EmoteDelay3_1`, `npc_gossip_texts`.`Emote3_1`, `npc_gossip_texts`.`EmoteDelay3_2`, `npc_gossip_texts`.`Emote3_2`, `npc_gossip_texts`.`prob4`, `npc_gossip_texts`.`text4_0`, `npc_gossip_texts`.`text4_1`, `npc_gossip_texts`.`lang4`, `npc_gossip_texts`.`EmoteDelay4_0`, `npc_gossip_texts`.`Emote4_0`, `npc_gossip_texts`.`EmoteDelay4_1`, `npc_gossip_texts`.`Emote4_1`, `npc_gossip_texts`.`EmoteDelay4_2`, `npc_gossip_texts`.`Emote4_2`, `npc_gossip_texts`.`prob5`, `npc_gossip_texts`.`text5_0`, `npc_gossip_texts`.`text5_1`, `npc_gossip_texts`.`lang5`, `npc_gossip_texts`.`EmoteDelay5_0`, `npc_gossip_texts`.`Emote5_0`, `npc_gossip_texts`.`EmoteDelay5_1`, `npc_gossip_texts`.`Emote5_1`, `npc_gossip_texts`.`EmoteDelay5_2`, `npc_gossip_texts`.`Emote5_2`, `npc_gossip_texts`.`prob6`, `npc_gossip_texts`.`text6_0`, `npc_gossip_texts`.`text6_1`, `npc_gossip_texts`.`lang6`, `npc_gossip_texts`.`EmoteDelay6_0`, `npc_gossip_texts`.`Emote6_0`, `npc_gossip_texts`.`EmoteDelay6_1`, `npc_gossip_texts`.`Emote6_1`, `npc_gossip_texts`.`EmoteDelay6_2`, `npc_gossip_texts`.`Emote6_2`, `npc_gossip_texts`.`prob7`, `npc_gossip_texts`.`text7_0`, `npc_gossip_texts`.`text7_1`, `npc_gossip_texts`.`lang7`, `npc_gossip_texts`.`EmoteDelay7_0`, `npc_gossip_texts`.`Emote7_0`, `npc_gossip_texts`.`EmoteDelay7_1`, `npc_gossip_texts`.`Emote7_1`, `npc_gossip_texts`.`EmoteDelay7_2`, `npc_gossip_texts`.`Emote7_2`
FROM `npc_gossip_texts` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `npc_gossip_texts` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `npc_gossip_texts`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `npc_gossip_texts` TO `npc_gossip_texts_old`, `npc_gossip_texts_new` TO `npc_gossip_texts`;
DROP TABLE `npc_gossip_texts_old`;
DROP TABLE IF EXISTS `player_classlevelstats_new`;
CREATE TABLE `player_classlevelstats_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '2',
  `class` tinyint unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL,
  `BaseHealth` int unsigned NOT NULL DEFAULT '0',
  `BaseMana` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`expansion`,`class`,`level`),
  UNIQUE KEY `unique_key` (`expansion`,`class`,`level`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 PACK_KEYS=0 COMMENT='Stores levels stats.'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `player_classlevelstats`.`class`, `player_classlevelstats`.`level`, `player_classlevelstats`.`BaseHealth`, `player_classlevelstats`.`BaseMana`
FROM `player_classlevelstats` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `class`, `level`, `e`, MAX(`b`) AS `b` FROM (SELECT `class`, `level`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `player_classlevelstats` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `class`, `level`, `e`) `newest`
ON `newest`.`class` = `player_classlevelstats`.`class` AND `newest`.`level` = `player_classlevelstats`.`level` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `player_classlevelstats` TO `player_classlevelstats_old`, `player_classlevelstats_new` TO `player_classlevelstats`;
DROP TABLE `player_classlevelstats_old`;
DROP TABLE IF EXISTS `player_levelstats_new`;
CREATE TABLE `player_levelstats_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '5',
  `race` tinyint unsigned NOT NULL,
  `class` tinyint unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL,
  `BaseStrength` smallint unsigned NOT NULL,
  `BaseAgility` smallint unsigned NOT NULL,
  `BaseStamina` smallint unsigned NOT NULL,
  `BaseIntellect` smallint unsigned NOT NULL,
  `BaseSpirit` smallint unsigned NOT NULL,
  PRIMARY KEY (`expansion`,`race`,`class`,`level`),
  UNIQUE KEY `unique_key` (`expansion`,`race`,`class`,`level`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb3 PACK_KEYS=0 COMMENT='Stores levels stats.'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `player_levelstats`.`race`, `player_levelstats`.`class`, `player_levelstats`.`level`, `player_levelstats`.`BaseStrength`, `player_levelstats`.`BaseAgility`, `player_levelstats`.`BaseStamina`, `player_levelstats`.`BaseIntellect`, `player_levelstats`.`BaseSpirit`
FROM `player_levelstats` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `race`, `class`, `level`, `e`, MAX(`b`) AS `b` FROM (SELECT `race`, `class`, `level`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `player_levelstats` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `race`, `class`, `level`, `e`) `newest`
ON `newest`.`race` = `player_levelstats`.`race` AND `newest`.`class` = `player_levelstats`.`class` AND `newest`.`level` = `player_levelstats`.`level` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `player_levelstats` TO `player_levelstats_old`, `player_levelstats_new` TO `player_levelstats`;
DROP TABLE `player_levelstats_old`;
DROP TABLE IF EXISTS `player_xp_for_level_new`;
CREATE TABLE `player_xp_for_level_new` (
  `player_lvl` tinyint unsigned NOT NULL,
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `next_lvl_req_xp` int unsigned NOT NULL,
  PRIMARY KEY (`player_lvl`,`expansion`),
  UNIQUE KEY `unique_index` (`player_lvl`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `player_xp_for_level`.`player_lvl`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `player_xp_for_level`.`next_lvl_req_xp`
FROM `player_xp_for_level` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `player_lvl`, `e`, MAX(`b`) AS `b` FROM (SELECT `player_lvl`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `player_xp_for_level` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `player_lvl`, `e`) `newest`
ON `newest`.`player_lvl` = `player_xp_for_level`.`player_lvl` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `player_xp_for_level` TO `player_xp_for_level_old`, `player_xp_for_level_new` TO `player_xp_for_level`;
DROP TABLE `player_xp_for_level_old`;
DROP TABLE IF EXISTS `playercreateinfo_new`;
CREATE TABLE `playercreateinfo_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '5',
  `race` tinyint unsigned NOT NULL DEFAULT '0',
  `class` tinyint unsigned NOT NULL DEFAULT '0',
  `mapID` int unsigned NOT NULL DEFAULT '0',
  `zoneID` int unsigned NOT NULL DEFAULT '0',
  `positionX` float NOT NULL DEFAULT '0',
  `positionY` float NOT NULL DEFAULT '0',
  `positionZ` float NOT NULL DEFAULT '0',
  `orientation` float NOT NULL DEFAULT '0',
  PRIMARY KEY (`expansion`,`race`,`class`),
  UNIQUE KEY `Unique` (`expansion`,`race`,`class`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Player System'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `playercreateinfo`.`race`, `playercreateinfo`.`class`, `playercreateinfo`.`mapID`, `playercreateinfo`.`zoneID`, `playercreateinfo`.`positionX`, `playercreateinfo`.`positionY`, `playercreateinfo`.`positionZ`, `playercreateinfo`.`orientation`
FROM `playercreateinfo` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `race`, `class`, `e`, MAX(`b`) AS `b` FROM (SELECT `race`, `class`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `playercreateinfo` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `race`, `class`, `e`) `newest`
ON `newest`.`race` = `playercreateinfo`.`race` AND `newest`.`class` = `playercreateinfo`.`class` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `playercreateinfo` TO `playercreateinfo_old`, `playercreateinfo_new` TO `playercreateinfo`;
DROP TABLE `playercreateinfo_old`;
DROP TABLE IF EXISTS `playercreateinfo_bars_new`;
CREATE TABLE `playercreateinfo_bars_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '5',
  `race` tinyint unsigned NOT NULL DEFAULT '0',
  `class` tinyint unsigned NOT NULL DEFAULT '0',
  `button` tinyint unsigned NOT NULL DEFAULT '0',
  `action` mediumint unsigned DEFAULT '0',
  `type` tinyint unsigned DEFAULT '0',
  `misc` tinyint unsigned DEFAULT '0',
  PRIMARY KEY (`expansion`,`race`,`class`,`button`),
  UNIQUE KEY `unique_index` (`expansion`,`race`,`class`,`button`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Player System'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `playercreateinfo_bars`.`race`, `playercreateinfo_bars`.`class`, `playercreateinfo_bars`.`button`, `playercreateinfo_bars`.`action`, `playercreateinfo_bars`.`type`, `playercreateinfo_bars`.`misc`
FROM `playercreateinfo_bars` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `race`, `class`, `e`, MAX(`b`) AS `b` FROM (SELECT `race`, `class`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `playercreateinfo_bars` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `race`, `class`, `e`) `newest`
ON `newest`.`race` = `playercreateinfo_bars`.`race` AND `newest`.`class` = `playercreateinfo_bars`.`class` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `playercreateinfo_bars` TO `playercreateinfo_bars_old`, `playercreateinfo_bars_new` TO `playercreateinfo_bars`;
DROP TABLE `playercreateinfo_bars_old`;
DROP TABLE IF EXISTS `playercreateinfo_items_new`;
CREATE TABLE `playercreateinfo_items_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `race` tinyint unsigned NOT NULL,
  `class` tinyint unsigned NOT NULL,
  `protoid` mediumint unsigned NOT NULL DEFAULT '0',
  `slotid` tinyint unsigned NOT NULL DEFAULT '0',
  `amount` tinyint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`expansion`,`race`,`class`,`protoid`),
  UNIQUE KEY `unique_index` (`expansion`,`race`,`class`,`protoid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Player System'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `playercreateinfo_items`.`race`, `playercreateinfo_items`.`class`, `playercreateinfo_items`.`protoid`, `playercreateinfo_items`.`slotid`, `playercreateinfo_items`.`amount`
FROM `playercreateinfo_items` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `race`, `class`, `protoid`, `e`, MAX(`b`) AS `b` FROM (SELECT `race`, `class`, `protoid`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `playercreateinfo_items` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `race`, `class`, `protoid`, `e`) `newest`
ON `newest`.`race` = `playercreateinfo_items`.`race` AND `newest`.`class` = `playercreateinfo_items`.`class` AND `newest`.`protoid` = `playercreateinfo_items`.`protoid` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `playercreateinfo_items` TO `playercreateinfo_items_old`, `playercreateinfo_items_new` TO `playercreateinfo_items`;
DROP TABLE `playercreateinfo_items_old`;
DROP TABLE IF EXISTS `playercreateinfo_skills_new`;
CREATE TABLE `playercreateinfo_skills_new` (
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '5',
  `raceMask` int unsigned NOT NULL DEFAULT '0',
  `classMask` int unsigned NOT NULL DEFAULT '0',
  `skillid` smallint unsigned NOT NULL DEFAULT '0',
  `level` smallint unsigned NOT NULL DEFAULT '0',
  `note` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`max_expansion`,`min_expansion`,`raceMask`,`classMask`,`skillid`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`max_expansion`,`min_expansion`,`raceMask`,`classMask`,`skillid`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=DYNAMIC COMMENT='Player System'
SELECT IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `raceMask`, `classMask`, `skillid`, `level`, `note`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `playercreateinfo_skills` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `playercreateinfo_skills` TO `playercreateinfo_skills_old`, `playercreateinfo_skills_new` TO `playercreateinfo_skills`;
DROP TABLE `playercreateinfo_skills_old`;
DROP TABLE IF EXISTS `playercreateinfo_spell_cast_new`;
CREATE TABLE `playercreateinfo_spell_cast_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '5',
  `raceMask` int unsigned NOT NULL DEFAULT '0',
  `classMask` int NOT NULL,
  `spellid` int unsigned NOT NULL DEFAULT '0',
  `note` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  PRIMARY KEY (`expansion`,`raceMask`,`classMask`,`spellid`),
  UNIQUE KEY `unique_index` (`expansion`,`raceMask`,`classMask`,`spellid`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Player System'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `playercreateinfo_spell_cast`.`raceMask`, `playercreateinfo_spell_cast`.`classMask`, `playercreateinfo_spell_cast`.`spellid`, `playercreateinfo_spell_cast`.`note`
FROM `playercreateinfo_spell_cast` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `e`, MAX(`b`) AS `b` FROM (SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `playercreateinfo_spell_cast` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `e`) `newest`
ON `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `playercreateinfo_spell_cast` TO `playercreateinfo_spell_cast_old`, `playercreateinfo_spell_cast_new` TO `playercreateinfo_spell_cast`;
DROP TABLE `playercreateinfo_spell_cast_old`;
DROP TABLE IF EXISTS `playercreateinfo_spell_learn_new`;
CREATE TABLE `playercreateinfo_spell_learn_new` (
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '5',
  `raceMask` int unsigned NOT NULL DEFAULT '0',
  `classMask` int NOT NULL DEFAULT '0',
  `spellid` int unsigned NOT NULL DEFAULT '0',
  `note` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`min_expansion`,`max_expansion`,`raceMask`,`classMask`,`spellid`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`min_expansion`,`max_expansion`,`raceMask`,`classMask`,`spellid`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=DYNAMIC COMMENT='Player System'
SELECT IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `raceMask`, `classMask`, `spellid`, `note`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `playercreateinfo_spell_learn` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `playercreateinfo_spell_learn` TO `playercreateinfo_spell_learn_old`, `playercreateinfo_spell_learn_new` TO `playercreateinfo_spell_learn`;
DROP TABLE `playercreateinfo_spell_learn_old`;
DROP TABLE IF EXISTS `quest_properties_new`;
CREATE TABLE `quest_properties_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `ZoneId` int unsigned NOT NULL DEFAULT '0',
  `sort` int unsigned NOT NULL DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  `MinLevel` int unsigned NOT NULL DEFAULT '0',
  `questlevel` int NOT NULL DEFAULT '0',
  `Type` int unsigned NOT NULL DEFAULT '0',
  `RequiredRaces` int unsigned NOT NULL DEFAULT '0',
  `RequiredClass` int unsigned NOT NULL DEFAULT '0',
  `RequiredTradeskill` int unsigned NOT NULL DEFAULT '0',
  `RequiredTradeskillValue` int unsigned NOT NULL DEFAULT '0',
  `RequiredRepFaction` int unsigned NOT NULL DEFAULT '0',
  `RequiredRepValue` int unsigned NOT NULL DEFAULT '0',
  `LimitTime` int unsigned NOT NULL DEFAULT '0',
  `SpecialFlags` int unsigned NOT NULL DEFAULT '0',
  `PrevQuestId` int unsigned NOT NULL DEFAULT '0',
  `NextQuestId` int unsigned NOT NULL DEFAULT '0',
  `srcItem` int unsigned NOT NULL DEFAULT '0',
  `SrcItemCount` int unsigned NOT NULL DEFAULT '0',
  `Title` char(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `Details` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `Objectives` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `CompletionText` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `IncompleteText` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `EndText` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `ObjectiveText1` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `ObjectiveText2` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `ObjectiveText3` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `ObjectiveText4` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `ReqItemId1` int unsigned NOT NULL DEFAULT '0',
  `ReqItemId2` int unsigned NOT NULL DEFAULT '0',
  `ReqItemId3` int unsigned NOT NULL DEFAULT '0',
  `ReqItemId4` int unsigned NOT NULL DEFAULT '0',
  `ReqItemId5` int unsigned NOT NULL DEFAULT '0',
  `ReqItemId6` int unsigned NOT NULL DEFAULT '0',
  `ReqItemCount1` int unsigned NOT NULL DEFAULT '0',
  `ReqItemCount2` int unsigned NOT NULL DEFAULT '0',
  `ReqItemCount3` int unsigned NOT NULL DEFAULT '0',
  `ReqItemCount4` int unsigned NOT NULL DEFAULT '0',
  `ReqItemCount5` int unsigned NOT NULL DEFAULT '0',
  `ReqItemCount6` int unsigned NOT NULL DEFAULT '0',
  `ReqKillMobOrGOId1` int NOT NULL DEFAULT '0',
  `ReqKillMobOrGOId2` int NOT NULL DEFAULT '0',
  `ReqKillMobOrGOId3` int NOT NULL DEFAULT '0',
  `ReqKillMobOrGOId4` int NOT NULL DEFAULT '0',
  `ReqKillMobOrGOCount1` int unsigned NOT NULL DEFAULT '0',
  `ReqKillMobOrGOCount2` int unsigned NOT NULL DEFAULT '0',
  `ReqKillMobOrGOCount3` int unsigned NOT NULL DEFAULT '0',
  `ReqKillMobOrGOCount4` int unsigned NOT NULL DEFAULT '0',
  `ReqCastSpellId1` int NOT NULL DEFAULT '0',
  `ReqCastSpellId2` int NOT NULL DEFAULT '0',
  `ReqCastSpellId3` int NOT NULL DEFAULT '0',
  `ReqCastSpellId4` int NOT NULL DEFAULT '0',
  `ReqEmoteId1` int unsigned DEFAULT '0',
  `ReqEmoteId2` int unsigned DEFAULT '0',
  `ReqEmoteId3` int unsigned DEFAULT '0',
  `ReqEmoteId4` int unsigned DEFAULT '0',
  `RewChoiceItemId1` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemId2` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemId3` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemId4` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemId5` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemId6` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemCount1` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemCount2` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemCount3` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemCount4` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemCount5` int unsigned NOT NULL DEFAULT '0',
  `RewChoiceItemCount6` int unsigned NOT NULL DEFAULT '0',
  `RewItemId1` int unsigned NOT NULL DEFAULT '0',
  `RewItemId2` int unsigned NOT NULL DEFAULT '0',
  `RewItemId3` int unsigned NOT NULL DEFAULT '0',
  `RewItemId4` int unsigned NOT NULL DEFAULT '0',
  `RewItemCount1` int unsigned NOT NULL DEFAULT '0',
  `RewItemCount2` int unsigned NOT NULL DEFAULT '0',
  `RewItemCount3` int unsigned NOT NULL DEFAULT '0',
  `RewItemCount4` int unsigned NOT NULL DEFAULT '0',
  `RewRepFaction1` int unsigned NOT NULL DEFAULT '0',
  `RewRepFaction2` int unsigned NOT NULL DEFAULT '0',
  `RewRepFaction3` int unsigned NOT NULL DEFAULT '0',
  `RewRepFaction4` int unsigned NOT NULL DEFAULT '0',
  `RewRepFaction5` int unsigned NOT NULL DEFAULT '0',
  `RewRepFaction6` int unsigned NOT NULL DEFAULT '0',
  `RewRepValue1` int NOT NULL DEFAULT '0',
  `RewRepValue2` int NOT NULL DEFAULT '0',
  `RewRepValue3` int NOT NULL DEFAULT '0',
  `RewRepValue4` int NOT NULL DEFAULT '0',
  `RewRepValue5` int NOT NULL DEFAULT '0',
  `RewRepValue6` int NOT NULL DEFAULT '0',
  `RewRepLimit` int unsigned NOT NULL DEFAULT '0',
  `RewMoney` int NOT NULL DEFAULT '0',
  `RewXP` int unsigned NOT NULL DEFAULT '0',
  `RewSpell` int unsigned NOT NULL DEFAULT '0',
  `CastSpell` int unsigned NOT NULL DEFAULT '0',
  `MailTemplateId` int unsigned NOT NULL DEFAULT '0',
  `MailDelaySecs` int unsigned NOT NULL DEFAULT '0',
  `MailSendItem` int unsigned NOT NULL DEFAULT '0',
  `PointMapId` int unsigned NOT NULL DEFAULT '0',
  `PointX` float NOT NULL DEFAULT '0',
  `PointY` float NOT NULL DEFAULT '0',
  `PointOpt` int unsigned NOT NULL DEFAULT '0',
  `RewardMoneyAtMaxLevel` int unsigned NOT NULL DEFAULT '0',
  `ExploreTrigger1` int unsigned NOT NULL DEFAULT '0',
  `ExploreTrigger2` int unsigned NOT NULL DEFAULT '0',
  `ExploreTrigger3` int unsigned NOT NULL DEFAULT '0',
  `ExploreTrigger4` int unsigned NOT NULL DEFAULT '0',
  `RequiredOneOfQuest` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `RequiredQuest1` int unsigned NOT NULL DEFAULT '0',
  `RequiredQuest2` int unsigned NOT NULL DEFAULT '0',
  `RequiredQuest3` int unsigned NOT NULL DEFAULT '0',
  `RequiredQuest4` int unsigned NOT NULL DEFAULT '0',
  `RemoveQuests` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `ReceiveItemId1` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemId2` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemId3` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemId4` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemCount1` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemCount2` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemCount3` int unsigned NOT NULL DEFAULT '0',
  `ReceiveItemCount4` int unsigned NOT NULL DEFAULT '0',
  `IsRepeatable` int NOT NULL DEFAULT '0',
  `bonushonor` int unsigned NOT NULL DEFAULT '0',
  `bonusarenapoints` int unsigned NOT NULL DEFAULT '0',
  `rewardtitleid` int unsigned NOT NULL DEFAULT '0',
  `rewardtalents` int unsigned NOT NULL DEFAULT '0',
  `suggestedplayers` int unsigned NOT NULL DEFAULT '0',
  `detailemotecount` int unsigned NOT NULL DEFAULT '0',
  `detailemote1` int unsigned NOT NULL DEFAULT '0',
  `detailemote2` int unsigned NOT NULL DEFAULT '0',
  `detailemote3` int unsigned NOT NULL DEFAULT '0',
  `detailemote4` int unsigned NOT NULL DEFAULT '0',
  `detailemotedelay1` int unsigned NOT NULL DEFAULT '0',
  `detailemotedelay2` int unsigned NOT NULL DEFAULT '0',
  `detailemotedelay3` int unsigned NOT NULL DEFAULT '0',
  `detailemotedelay4` int unsigned NOT NULL DEFAULT '0',
  `completionemotecnt` int unsigned NOT NULL DEFAULT '0',
  `completionemote1` int unsigned NOT NULL DEFAULT '0',
  `completionemote2` int unsigned NOT NULL DEFAULT '0',
  `completionemote3` int unsigned NOT NULL DEFAULT '0',
  `completionemote4` int unsigned NOT NULL DEFAULT '0',
  `completionemotedelay1` int unsigned NOT NULL DEFAULT '0',
  `completionemotedelay2` int unsigned NOT NULL DEFAULT '0',
  `completionemotedelay3` int unsigned NOT NULL DEFAULT '0',
  `completionemotedelay4` int unsigned NOT NULL DEFAULT '0',
  `completeemote` int unsigned NOT NULL DEFAULT '0',
  `incompleteemote` int unsigned NOT NULL DEFAULT '0',
  `iscompletedbyspelleffect` int unsigned NOT NULL DEFAULT '0',
  `RewXPId` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`),
  UNIQUE KEY `unique_index` (`entry`,`expansion`),
  KEY `ReqKillMobOrGOId` (`ReqKillMobOrGOId1`,`ReqKillMobOrGOId2`,`ReqKillMobOrGOId3`,`ReqKillMobOrGOId4`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Quests System'
SELECT `quest_properties`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `quest_properties`.`ZoneId`, `quest_properties`.`sort`, `quest_properties`.`flags`, `quest_properties`.`MinLevel`, `quest_properties`.`questlevel`, `quest_properties`.`Type`, `quest_properties`.`RequiredRaces`, `quest_properties`.`RequiredClass`, `quest_properties`.`RequiredTradeskill`, `quest_properties`.`RequiredTradeskillValue`, `quest_properties`.`RequiredRepFaction`, `quest_properties`.`RequiredRepValue`, `quest_properties`.`LimitTime`, `quest_properties`.`SpecialFlags`, `quest_properties`.`PrevQuestId`, `quest_properties`.`NextQuestId`, `quest_properties`.`srcItem`, `quest_properties`.`SrcItemCount`, `quest_properties`.`Title`, `quest_properties`.`Details`, `quest_properties`.`Objectives`, `quest_properties`.`CompletionText`, `quest_properties`.`IncompleteText`, `quest_properties`.`EndText`, `quest_properties`.`ObjectiveText1`, `quest_properties`.`ObjectiveText2`, `quest_properties`.`ObjectiveText3`, `quest_properties`.`ObjectiveText4`, `quest_properties`.`ReqItemId1`, `quest_properties`.`ReqItemId2`, `quest_properties`.`ReqItemId3`, `quest_properties`.`ReqItemId4`, `quest_properties`.`ReqItemId5`, `quest_properties`.`ReqItemId6`, `quest_properties`.`ReqItemCount1`, `quest_properties`.`ReqItemCount2`, `quest_properties`.`ReqItemCount3`, `quest_properties`.`ReqItemCount4`, `quest_properties`.`ReqItemCount5`, `quest_properties`.`ReqItemCount6`, `quest_properties`.`ReqKillMobOrGOId1`, `quest_properties`.`ReqKillMobOrGOId2`, `quest_properties`.`ReqKillMobOrGOId3`, `quest_properties`.`ReqKillMobOrGOId4`, `quest_properties`.`ReqKillMobOrGOCount1`, `quest_properties`.`ReqKillMobOrGOCount2`, `quest_properties`.`ReqKillMobOrGOCount3`, `quest_properties`.`ReqKillMobOrGOCount4`, `quest_properties`.`ReqCastSpellId1`, `quest_properties`.`ReqCastSpellId2`, `quest_properties`.`ReqCastSpellId3`, `quest_properties`.`ReqCastSpellId4`, `quest_properties`.`ReqEmoteId1`, `quest_properties`.`ReqEmoteId2`, `quest_properties`.`ReqEmoteId3`, `quest_properties`.`ReqEmoteId4`, `quest_properties`.`RewChoiceItemId1`, `quest_properties`.`RewChoiceItemId2`, `quest_properties`.`RewChoiceItemId3`, `quest_properties`.`RewChoiceItemId4`, `quest_properties`.`RewChoiceItemId5`, `quest_properties`.`RewChoiceItemId6`, `quest_properties`.`RewChoiceItemCount1`, `quest_properties`.`RewChoiceItemCount2`, `quest_properties`.`RewChoiceItemCount3`, `quest_properties`.`RewChoiceItemCount4`, `quest_properties`.`RewChoiceItemCount5`, `quest_properties`.`RewChoiceItemCount6`, `quest_properties`.`RewItemId1`, `quest_properties`.`RewItemId2`, `quest_properties`.`RewItemId3`, `quest_properties`.`RewItemId4`, `quest_properties`.`RewItemCount1`, `quest_properties`.`RewItemCount2`, `quest_properties`.`RewItemCount3`, `quest_properties`.`RewItemCount4`, `quest_properties`.`RewRepFaction1`, `quest_properties`.`RewRepFaction2`, `quest_properties`.`RewRepFaction3`, `quest_properties`.`RewRepFaction4`, `quest_properties`.`RewRepFaction5`, `quest_properties`.`RewRepFaction6`, `quest_properties`.`RewRepValue1`, `quest_properties`.`RewRepValue2`, `quest_properties`.`RewRepValue3`, `quest_properties`.`RewRepValue4`, `quest_properties`.`RewRepValue5`, `quest_properties`.`RewRepValue6`, `quest_properties`.`RewRepLimit`, `quest_properties`.`RewMoney`, `quest_properties`.`RewXP`, `quest_properties`.`RewSpell`, `quest_properties`.`CastSpell`, `quest_properties`.`MailTemplateId`, `quest_properties`.`MailDelaySecs`, `quest_properties`.`MailSendItem`, `quest_properties`.`PointMapId`, `quest_properties`.`PointX`, `quest_properties`.`PointY`, `quest_properties`.`PointOpt`, `quest_properties`.`RewardMoneyAtMaxLevel`, `quest_properties`.`ExploreTrigger1`, `quest_properties`.`ExploreTrigger2`, `quest_properties`.`ExploreTrigger3`, `quest_properties`.`ExploreTrigger4`, `quest_properties`.`RequiredOneOfQuest`, `quest_properties`.`RequiredQuest1`, `quest_properties`.`RequiredQuest2`, `quest_properties`.`RequiredQuest3`, `quest_properties`.`RequiredQuest4`, `quest_properties`.`RemoveQuests`, `quest_properties`.`ReceiveItemId1`, `quest_properties`.`ReceiveItemId2`, `quest_properties`.`ReceiveItemId3`, `quest_properties`.`ReceiveItemId4`, `quest_properties`.`ReceiveItemCount1`, `quest_properties`.`ReceiveItemCount2`, `quest_properties`.`ReceiveItemCount3`, `quest_properties`.`ReceiveItemCount4`, `quest_properties`.`IsRepeatable`, `quest_properties`.`bonushonor`, `quest_properties`.`bonusarenapoints`, `quest_properties`.`rewardtitleid`, `quest_properties`.`rewardtalents`, `quest_properties`.`suggestedplayers`, `quest_properties`.`detailemotecount`, `quest_properties`.`detailemote1`, `quest_properties`.`detailemote2`, `quest_properties`.`detailemote3`, `quest_properties`.`detailemote4`, `quest_properties`.`detailemotedelay1`, `quest_properties`.`detailemotedelay2`, `quest_properties`.`detailemotedelay3`, `quest_properties`.`detailemotedelay4`, `quest_properties`.`completionemotecnt`, `quest_properties`.`completionemote1`, `quest_properties`.`completionemote2`, `quest_properties`.`completionemote3`, `quest_properties`.`completionemote4`, `quest_properties`.`completionemotedelay1`, `quest_properties`.`completionemotedelay2`, `quest_properties`.`completionemotedelay3`, `quest_properties`.`completionemotedelay4`, `quest_properties`.`completeemote`, `quest_properties`.`incompleteemote`, `quest_properties`.`iscompletedbyspelleffect`, `quest_properties`.`RewXPId`
FROM `quest_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `quest_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `quest_properties`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `quest_properties` TO `quest_properties_old`, `quest_properties_new` TO `quest_properties`;
DROP TABLE `quest_properties_old`;
DROP TABLE IF EXISTS `quest_properties_currencies_new`;
CREATE TABLE `quest_properties_currencies_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `RewardCurrencyId1` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyId2` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyId3` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyId4` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyCount1` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyCount2` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyCount3` int unsigned NOT NULL DEFAULT '0',
  `RewardCurrencyCount4` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Quest currency rewards (Cata+)'
SELECT `quest_properties_currencies`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `quest_properties_currencies`.`RewardCurrencyId1`, `quest_properties_currencies`.`RewardCurrencyId2`, `quest_properties_currencies`.`RewardCurrencyId3`, `quest_properties_currencies`.`RewardCurrencyId4`, `quest_properties_currencies`.`RewardCurrencyCount1`, `quest_properties_currencies`.`RewardCurrencyCount2`, `quest_properties_currencies`.`RewardCurrencyCount3`, `quest_properties_currencies`.`RewardCurrencyCount4`
FROM `quest_properties_currencies` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `quest_properties_currencies` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `quest_properties_currencies`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `quest_properties_currencies` TO `quest_properties_currencies_old`, `quest_properties_currencies_new` TO `quest_properties_currencies`;
DROP TABLE `quest_properties_currencies_old`;
DROP TABLE IF EXISTS `recall_new`;
CREATE TABLE `recall_new` (
  `id` bigint unsigned NOT NULL AUTO_INCREMENT,
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL,
  `MapId` int unsigned NOT NULL DEFAULT '0',
  `positionX` float NOT NULL DEFAULT '0',
  `positionY` float NOT NULL DEFAULT '0',
  `positionZ` float NOT NULL DEFAULT '0',
  `Orientation` float unsigned NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`id`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`id`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Tele Command'
SELECT IF(`min_build` = 15595 AND `id` IN (804, 805, 808, 809), `id` + 6000, `id`) AS `id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `name`, `MapId`, `positionX`, `positionY`, `positionZ`, `Orientation`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `recall` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `recall` TO `recall_old`, `recall_new` TO `recall`;
DROP TABLE `recall_old`;
DROP TABLE IF EXISTS `skill_line_new`;
CREATE TABLE `skill_line_new` (
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `id` smallint unsigned NOT NULL COMMENT 'skill line id',
  `category` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'skill line category',
  `parent` smallint unsigned NOT NULL DEFAULT '0' COMMENT 'parent skill line of an expansion line',
  `tier` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'tier index below the parent',
  `name` varchar(64) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`id`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Skill System'
SELECT IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `skill_line`.`id`, `skill_line`.`category`, `skill_line`.`parent`, `skill_line`.`tier`, `skill_line`.`name`
FROM `skill_line` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `id`, `e`, MAX(`b`) AS `b` FROM (SELECT `id`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `skill_line` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `id`, `e`) `newest`
ON `newest`.`id` = `skill_line`.`id` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `skill_line` TO `skill_line_old`, `skill_line_new` TO `skill_line`;
DROP TABLE `skill_line_old`;
DROP TABLE IF EXISTS `spell_coefficient_override_new`;
CREATE TABLE `spell_coefficient_override_new` (
  `spell_id` int unsigned NOT NULL DEFAULT '0',
  `effectIndex` tinyint unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `sp_coefficient` float DEFAULT NULL,
  `ap_coefficient` float DEFAULT NULL,
  `flags` tinyint unsigned NOT NULL DEFAULT '0',
  `description` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`spell_id`,`effectIndex`,`min_expansion`,`timeline_mask`),
  KEY `spell_id` (`spell_id`) USING BTREE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Spell System'
SELECT `spell_id`, `effectIndex`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `sp_coefficient`, `ap_coefficient`, `flags`, `description`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `spell_coefficient_override` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `spell_coefficient_override` TO `spell_coefficient_override_old`, `spell_coefficient_override_new` TO `spell_coefficient_override`;
DROP TABLE `spell_coefficient_override_old`;
DROP TABLE IF EXISTS `spell_ranks_new`;
CREATE TABLE `spell_ranks_new` (
  `spell_id` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `first_spell` int unsigned NOT NULL DEFAULT '0',
  `rank` tinyint unsigned NOT NULL DEFAULT '0',
  `comment` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`first_spell`,`rank`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`spell_id`,`min_expansion`,`timeline_mask`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=DYNAMIC COMMENT='Spell Rank Data'
SELECT `spell_id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `first_spell`, `rank`, `comment`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `spell_ranks` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `spell_ranks` TO `spell_ranks_old`, `spell_ranks_new` TO `spell_ranks`;
DROP TABLE `spell_ranks_old`;
DROP TABLE IF EXISTS `totemdisplayids_new`;
CREATE TABLE `totemdisplayids_new` (
  `race` smallint NOT NULL,
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `totem` int NOT NULL,
  `displayid` int DEFAULT NULL,
  PRIMARY KEY (`race`,`expansion`,`totem`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `totemdisplayids`.`race`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `totemdisplayids`.`totem`, `totemdisplayids`.`displayid`
FROM `totemdisplayids` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `race`, `totem`, `e`, MAX(`b`) AS `b` FROM (SELECT `race`, `totem`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `totemdisplayids` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `race`, `totem`, `e`) `newest`
ON `newest`.`race` = `totemdisplayids`.`race` AND `newest`.`totem` = `totemdisplayids`.`totem` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `totemdisplayids` TO `totemdisplayids_old`, `totemdisplayids_new` TO `totemdisplayids`;
DROP TABLE `totemdisplayids_old`;
DROP TABLE IF EXISTS `trainer_properties_new`;
CREATE TABLE `trainer_properties_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `required_skill` int unsigned NOT NULL DEFAULT '0',
  `required_skillvalue` int unsigned DEFAULT '0',
  `req_class` int unsigned NOT NULL DEFAULT '0',
  `RequiredRace` int NOT NULL DEFAULT '0',
  `RequiredReputation` int NOT NULL DEFAULT '0',
  `RequiredReputationValue` int NOT NULL DEFAULT '0',
  `trainer_type` int unsigned NOT NULL DEFAULT '0',
  `trainer_ui_window_message` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci,
  `can_train_gossip_textid` int NOT NULL,
  `cannot_train_gossip_textid` int NOT NULL,
  `spellset_id` int DEFAULT '0',
  `can_train_max_level` int DEFAULT '0',
  `can_train_min_skill_value` int DEFAULT '0',
  `can_train_max_skill_value` int DEFAULT '0',
  `comment` varchar(250) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  PRIMARY KEY (`entry`,`expansion`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
SELECT `trainer_properties`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `trainer_properties`.`required_skill`, `trainer_properties`.`required_skillvalue`, `trainer_properties`.`req_class`, `trainer_properties`.`RequiredRace`, `trainer_properties`.`RequiredReputation`, `trainer_properties`.`RequiredReputationValue`, `trainer_properties`.`trainer_type`, `trainer_properties`.`trainer_ui_window_message`, `trainer_properties`.`can_train_gossip_textid`, `trainer_properties`.`cannot_train_gossip_textid`, `trainer_properties`.`spellset_id`, `trainer_properties`.`can_train_max_level`, `trainer_properties`.`can_train_min_skill_value`, `trainer_properties`.`can_train_max_skill_value`, `trainer_properties`.`comment`
FROM `trainer_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `trainer_properties` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `trainer_properties`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `trainer_properties` TO `trainer_properties_old`, `trainer_properties_new` TO `trainer_properties`;
DROP TABLE `trainer_properties_old`;
DROP TABLE IF EXISTS `trainer_properties_spellset_new`;
CREATE TABLE `trainer_properties_spellset_new` (
  `id` int unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '4',
  `cast_spell` int unsigned NOT NULL DEFAULT '0',
  `learn_spell` int unsigned NOT NULL,
  `spellcost` int unsigned NOT NULL DEFAULT '0',
  `reqspell` int unsigned NOT NULL DEFAULT '0',
  `reqskill` int unsigned NOT NULL DEFAULT '0',
  `reqskillvalue` int unsigned NOT NULL DEFAULT '0',
  `reqlevel` int unsigned NOT NULL DEFAULT '0',
  `deletespell` int unsigned NOT NULL DEFAULT '0',
  `static` int unsigned NOT NULL DEFAULT '0',
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  UNIQUE KEY `id` (`id`,`min_expansion`,`cast_spell`,`learn_spell`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Trainer System'
SELECT `id`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `cast_spell`, `learn_spell`, `spellcost`, `reqspell`, `reqskill`, `reqskillvalue`, `reqlevel`, `deletespell`, `static`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `trainer_properties_spellset` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `trainer_properties_spellset` TO `trainer_properties_spellset_old`, `trainer_properties_spellset_new` TO `trainer_properties_spellset`;
DROP TABLE `trainer_properties_spellset_old`;
DROP TABLE IF EXISTS `transport_data_new`;
CREATE TABLE `transport_data_new` (
  `entry` mediumint unsigned NOT NULL DEFAULT '0',
  `min_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `max_expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `name` text CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci,
  `timeline_mask` tinyint unsigned NOT NULL DEFAULT '1',
  PRIMARY KEY (`entry`,`min_expansion`,`timeline_mask`),
  UNIQUE KEY `unique_index` (`entry`,`min_expansion`,`timeline_mask`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci ROW_FORMAT=FIXED COMMENT='Transports'
SELECT `entry`, IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) AS `min_expansion`, IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END) AS `max_expansion`, `name`, COALESCE(`timeline_mask`, 1) AS `timeline_mask`
FROM `transport_data` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `min_build`, CAST(NULL AS SIGNED) AS `max_build`, CAST(NULL AS SIGNED) AS `min_expansion`, CAST(NULL AS SIGNED) AS `max_expansion`, CAST(NULL AS SIGNED) AS `timeline_mask`) `missing`
WHERE IF(`min_build` IS NULL, `min_expansion`, CASE WHEN `min_build` <= 5875 THEN 1 WHEN `min_build` <= 8606 THEN 2 WHEN `min_build` <= 12340 THEN 3 WHEN `min_build` <= 15595 THEN 4 WHEN `min_build` <= 18414 THEN 5 WHEN `min_build` <= 21742 THEN 6 WHEN `min_build` <= 26972 THEN 7 WHEN `min_build` <= 35662 THEN 8 WHEN `min_build` <= 45745 THEN 9 WHEN `min_build` <= 55664 THEN 10 WHEN `min_build` <= 65299 THEN 11 ELSE 12 END) <= IF(`max_build` IS NULL, `max_expansion`, CASE WHEN `max_build` >= 70783 THEN 12 WHEN `max_build` >= 65299 THEN 11 WHEN `max_build` >= 55664 THEN 10 WHEN `max_build` >= 45745 THEN 9 WHEN `max_build` >= 35662 THEN 8 WHEN `max_build` >= 26972 THEN 7 WHEN `max_build` >= 21742 THEN 6 WHEN `max_build` >= 18414 THEN 5 WHEN `max_build` >= 15595 THEN 4 WHEN `max_build` >= 12340 THEN 3 WHEN `max_build` >= 8606 THEN 2 WHEN `max_build` >= 5875 THEN 1 ELSE 0 END);
RENAME TABLE `transport_data` TO `transport_data_old`, `transport_data_new` TO `transport_data`;
DROP TABLE `transport_data_old`;
DROP TABLE IF EXISTS `vendors_new`;
CREATE TABLE `vendors_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '1',
  `item` int unsigned NOT NULL DEFAULT '0',
  `amount` int NOT NULL DEFAULT '0',
  `max_amount` int NOT NULL DEFAULT '0',
  `inctime` bigint NOT NULL DEFAULT '0',
  `extended_cost` int NOT NULL DEFAULT '0',
  `comment` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '',
  PRIMARY KEY (`entry`,`expansion`,`item`,`extended_cost`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NPC System'
SELECT `vendors`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `vendors`.`item`, `vendors`.`amount`, `vendors`.`max_amount`, `vendors`.`inctime`, `vendors`.`extended_cost`, `vendors`.`comment`
FROM `vendors` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `vendors` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `vendors`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `vendors` TO `vendors_old`, `vendors_new` TO `vendors`;
DROP TABLE `vendors_old`;
DROP TABLE IF EXISTS `worldmap_info_new`;
CREATE TABLE `worldmap_info_new` (
  `entry` int unsigned NOT NULL DEFAULT '0',
  `expansion` tinyint unsigned NOT NULL DEFAULT '3',
  `screenid` int unsigned DEFAULT '0',
  `type` int unsigned DEFAULT '0',
  `maxplayers` int unsigned DEFAULT '0',
  `minlevel` int unsigned DEFAULT '1',
  `minlevel_heroic` int unsigned NOT NULL DEFAULT '0',
  `repopx` float DEFAULT '0',
  `repopy` float DEFAULT '0',
  `repopz` float DEFAULT '0',
  `repopentry` int unsigned DEFAULT '0',
  `area_name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  `cooldown` int unsigned NOT NULL DEFAULT '0',
  `lvl_mod_a` int unsigned NOT NULL DEFAULT '0',
  `required_quest_A` int unsigned NOT NULL DEFAULT '0',
  `required_quest_H` int unsigned NOT NULL DEFAULT '0',
  `required_item` int unsigned NOT NULL DEFAULT '0',
  `heroic_keyid_1` int NOT NULL DEFAULT '0',
  `heroic_keyid_2` int NOT NULL DEFAULT '0',
  `viewingDistance` float NOT NULL DEFAULT '80',
  `required_checkpoint` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`entry`,`expansion`),
  UNIQUE KEY `unique_index` (`entry`,`expansion`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='World System'
SELECT `worldmap_info`.`entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `expansion`, `worldmap_info`.`screenid`, `worldmap_info`.`type`, `worldmap_info`.`maxplayers`, `worldmap_info`.`minlevel`, `worldmap_info`.`minlevel_heroic`, `worldmap_info`.`repopx`, `worldmap_info`.`repopy`, `worldmap_info`.`repopz`, `worldmap_info`.`repopentry`, `worldmap_info`.`area_name`, `worldmap_info`.`flags`, `worldmap_info`.`cooldown`, `worldmap_info`.`lvl_mod_a`, `worldmap_info`.`required_quest_A`, `worldmap_info`.`required_quest_H`, `worldmap_info`.`required_item`, `worldmap_info`.`heroic_keyid_1`, `worldmap_info`.`heroic_keyid_2`, `worldmap_info`.`viewingDistance`, `worldmap_info`.`required_checkpoint`
FROM `worldmap_info` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`
JOIN (SELECT `entry`, `e`, MAX(`b`) AS `b` FROM (SELECT `entry`, IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AS `e`, COALESCE(`build`, 0) AS `b` FROM `worldmap_info` NATURAL LEFT JOIN (SELECT CAST(NULL AS SIGNED) AS `build`, CAST(NULL AS SIGNED) AS `expansion`) `missing`) `every` GROUP BY `entry`, `e`) `newest`
ON `newest`.`entry` = `worldmap_info`.`entry` AND `newest`.`e` = IF(`build` IS NULL, `expansion`, CASE WHEN `build` <= 5875 THEN 1 WHEN `build` <= 8606 THEN 2 WHEN `build` <= 12340 THEN 3 WHEN `build` <= 15595 THEN 4 WHEN `build` <= 18414 THEN 5 WHEN `build` <= 21742 THEN 6 WHEN `build` <= 26972 THEN 7 WHEN `build` <= 35662 THEN 8 WHEN `build` <= 45745 THEN 9 WHEN `build` <= 55664 THEN 10 WHEN `build` <= 65299 THEN 11 ELSE 12 END) AND `newest`.`b` = COALESCE(`build`, 0);
RENAME TABLE `worldmap_info` TO `worldmap_info_old`, `worldmap_info_new` TO `worldmap_info`;
DROP TABLE `worldmap_info_old`;

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('295', '20261202-00_expansion_columns');
