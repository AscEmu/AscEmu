-- Creatures of a Vanilla server have a model of the 1.12 client
-- the rows of expansion 1 named models that came with later clients

-- TBC and WotLK keep the models they have
INSERT INTO `creature_properties` (`entry`, `expansion`, `killcredit1`, `killcredit2`, `male_displayid`, `female_displayid`, `male_displayid2`, `female_displayid2`, `name`, `subname`, `icon_name`, `type_flags`, `type`, `family`, `rank`, `encounter`, `base_attack_mod`, `range_attack_mod`, `leader`, `minlevel`, `maxlevel`, `faction`, `minhealth`, `maxhealth`, `mana`, `scale`, `npcflags`, `attacktime`, `attack_school`, `mindamage`, `maxdamage`, `can_ranged`, `rangedattacktime`, `rangedmindamage`, `rangedmaxdamage`, `respawntime`, `armor`, `resistance1`, `resistance2`, `resistance3`, `resistance4`, `resistance5`, `resistance6`, `combat_reach`, `bounding_radius`, `auras`, `boss`, `money`, `isTriggerNpc`, `walk_speed`, `run_speed`, `fly_speed`, `extra_a9_flags`, `spell1`, `spell2`, `spell3`, `spell4`, `spell5`, `spell6`, `spell7`, `spell8`, `spell_flags`, `modImmunities`, `isTrainingDummy`, `guardtype`, `summonguard`, `spelldataid`, `vehicleid`, `rooted`, `questitem1`, `questitem2`, `questitem3`, `questitem4`, `questitem5`, `questitem6`, `waypointid`, `gossipId`)
SELECT `entry`, 2, `killcredit1`, `killcredit2`, `male_displayid`, `female_displayid`, `male_displayid2`, `female_displayid2`, `name`, `subname`, `icon_name`, `type_flags`, `type`, `family`, `rank`, `encounter`, `base_attack_mod`, `range_attack_mod`, `leader`, `minlevel`, `maxlevel`, `faction`, `minhealth`, `maxhealth`, `mana`, `scale`, `npcflags`, `attacktime`, `attack_school`, `mindamage`, `maxdamage`, `can_ranged`, `rangedattacktime`, `rangedmindamage`, `rangedmaxdamage`, `respawntime`, `armor`, `resistance1`, `resistance2`, `resistance3`, `resistance4`, `resistance5`, `resistance6`, `combat_reach`, `bounding_radius`, `auras`, `boss`, `money`, `isTriggerNpc`, `walk_speed`, `run_speed`, `fly_speed`, `extra_a9_flags`, `spell1`, `spell2`, `spell3`, `spell4`, `spell5`, `spell6`, `spell7`, `spell8`, `spell_flags`, `modImmunities`, `isTrainingDummy`, `guardtype`, `summonguard`, `spelldataid`, `vehicleid`, `rooted`, `questitem1`, `questitem2`, `questitem3`, `questitem4`, `questitem5`, `questitem6`, `waypointid`, `gossipId` FROM `creature_properties` WHERE `expansion` = 1 AND `entry` IN (
    522, 1156, 1410, 1490, 1752, 1776, 1964, 2032, 2615, 2691, 2692, 2693, 2694, 2888,
    3339, 3465, 3727, 3728, 3730, 3794, 3795, 4198, 4274, 4456, 4834, 5057, 5184, 5353,
    5355, 5498, 5879, 6110, 6111, 6198, 6199, 7486, 7487, 7505, 7506, 7801, 7826, 7844,
    7845, 8214, 8395, 8563, 8564, 8565, 8578, 8581, 9637, 9687, 9688, 9689, 9836, 10182,
    10217, 10304, 10505, 10824, 10929, 10976, 11100, 11101, 11198, 11704, 11705, 11706, 11707, 11874,
    12141, 12322, 13085, 14327, 14348, 14387, 14824, 15218, 15349, 15363, 15384, 15463, 15608, 15803,
    16167, 16297);

-- these models are not in the TBC client either, WotLK keeps them
INSERT INTO `creature_properties` (`entry`, `expansion`, `killcredit1`, `killcredit2`, `male_displayid`, `female_displayid`, `male_displayid2`, `female_displayid2`, `name`, `subname`, `icon_name`, `type_flags`, `type`, `family`, `rank`, `encounter`, `base_attack_mod`, `range_attack_mod`, `leader`, `minlevel`, `maxlevel`, `faction`, `minhealth`, `maxhealth`, `mana`, `scale`, `npcflags`, `attacktime`, `attack_school`, `mindamage`, `maxdamage`, `can_ranged`, `rangedattacktime`, `rangedmindamage`, `rangedmaxdamage`, `respawntime`, `armor`, `resistance1`, `resistance2`, `resistance3`, `resistance4`, `resistance5`, `resistance6`, `combat_reach`, `bounding_radius`, `auras`, `boss`, `money`, `isTriggerNpc`, `walk_speed`, `run_speed`, `fly_speed`, `extra_a9_flags`, `spell1`, `spell2`, `spell3`, `spell4`, `spell5`, `spell6`, `spell7`, `spell8`, `spell_flags`, `modImmunities`, `isTrainingDummy`, `guardtype`, `summonguard`, `spelldataid`, `vehicleid`, `rooted`, `questitem1`, `questitem2`, `questitem3`, `questitem4`, `questitem5`, `questitem6`, `waypointid`, `gossipId`)
SELECT `entry`, 3, `killcredit1`, `killcredit2`, `male_displayid`, `female_displayid`, `male_displayid2`, `female_displayid2`, `name`, `subname`, `icon_name`, `type_flags`, `type`, `family`, `rank`, `encounter`, `base_attack_mod`, `range_attack_mod`, `leader`, `minlevel`, `maxlevel`, `faction`, `minhealth`, `maxhealth`, `mana`, `scale`, `npcflags`, `attacktime`, `attack_school`, `mindamage`, `maxdamage`, `can_ranged`, `rangedattacktime`, `rangedmindamage`, `rangedmaxdamage`, `respawntime`, `armor`, `resistance1`, `resistance2`, `resistance3`, `resistance4`, `resistance5`, `resistance6`, `combat_reach`, `bounding_radius`, `auras`, `boss`, `money`, `isTriggerNpc`, `walk_speed`, `run_speed`, `fly_speed`, `extra_a9_flags`, `spell1`, `spell2`, `spell3`, `spell4`, `spell5`, `spell6`, `spell7`, `spell8`, `spell_flags`, `modImmunities`, `isTrainingDummy`, `guardtype`, `summonguard`, `spelldataid`, `vehicleid`, `rooted`, `questitem1`, `questitem2`, `questitem3`, `questitem4`, `questitem5`, `questitem6`, `waypointid`, `gossipId` FROM `creature_properties` WHERE `expansion` = 1 AND `entry` IN (
    29, 1293, 5936, 12678, 14688, 16390, 16983, 16984, 17598);

UPDATE `creature_properties` SET `male_displayid` = 143, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 29 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 604, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 69 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 447, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 299 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 612, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 522 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5606, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 706 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5609, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 808 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5605, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 946 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5608, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1120 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5607, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1121 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5612, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1122 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5626, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1123 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5613, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1124 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 1643, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1156 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 1428, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1293 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 5610, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1397 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 0, `female_displayid` = 4718, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1410 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 317, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1490 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11655, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1747 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4731, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1752 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11650, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1776 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 864, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 1964 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11448, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2032 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3986, `female_displayid` = 3990, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2552 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3993, `female_displayid` = 3994, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2553 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3991, `female_displayid` = 3992, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2554 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3995, `female_displayid` = 3996, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2555 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3997, `female_displayid` = 3998, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2556 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4000, `female_displayid` = 3999, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2557 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4001, `female_displayid` = 4002, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2558 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10952, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2615 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6491, `female_displayid` = 6492, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2639 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6542, `female_displayid` = 6543, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2640 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6538, `female_displayid` = 6539, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2645 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6479, `female_displayid` = 6481, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2649 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6480, `female_displayid` = 6482, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2650 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6483, `female_displayid` = 6484, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2651 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6485, `female_displayid` = 6486, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2652 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6489, `female_displayid` = 6490, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2653 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6487, `female_displayid` = 6488, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2654 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6547, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2691 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6549, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2692 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6546, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2693 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6548, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2694 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 9752, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 2888 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4245, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 3339 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4244, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 3465 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 1643, `female_displayid` = 0, `male_displayid2` = 5577, `female_displayid2` = 0 WHERE `entry` = 3727 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4220, `female_displayid` = 4221, `male_displayid2` = 10857, `female_displayid2` = 0 WHERE `entry` = 3728 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 9751, `female_displayid` = 4223, `male_displayid2` = 1643, `female_displayid2` = 0 WHERE `entry` = 3730 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 2572, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 3794 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 2572, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 3795 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 2240, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4198 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 2352, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4274 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4691, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4456 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6508, `female_displayid` = 6509, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4465 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6512, `female_displayid` = 6513, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4466 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6535, `female_displayid` = 6536, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4467 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4676, `female_displayid` = 4675, `male_displayid2` = 4678, `female_displayid2` = 0 WHERE `entry` = 4834 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 0, `female_displayid` = 2970, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 4968 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3016, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 5057 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4679, `female_displayid` = 4677, `male_displayid2` = 4680, `female_displayid2` = 0 WHERE `entry` = 5184 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4494, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 5353 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 8471, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 5355 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 3293, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 5498 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4683, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 5879 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4591, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 5936 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4683, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 6110 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4683, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 6111 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7922, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 6198 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7923, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 6199 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7486 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7487 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6630, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7505 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6631, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7506 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6485, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7780 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6994, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7801 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7010, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7826 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4683, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7844 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4683, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7845 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7006, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 7937 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4731, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8214 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6512, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8216 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 6479, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8219 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7604, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8395 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10382, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8563 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10379, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8564 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10381, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8565 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7872, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8578 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7874, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 8581 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 9733, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 9237 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4589, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 9637 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 9687 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 9688 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 9689 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 9149, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 9836 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 0, `female_displayid` = 11657, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10181 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11660, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10182 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4589, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10217 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 9754, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10304 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 2582, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10404 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11069, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10505 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10357, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10540 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10375, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10824 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10199, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10929 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11394, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 10976 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4587, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11100 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4587, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11101 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11650, `female_displayid` = 0, `male_displayid2` = 11651, `female_displayid2` = 0 WHERE `entry` = 11198 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11320, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11391 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11668, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11704 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11669, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11705 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11671, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11706 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11672, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11707 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11650, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 11874 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 12141 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10375, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 12322 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 2281, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 12678 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 13150, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 13085 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14378, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14327 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14394, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14348 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7010, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14387 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14694, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14688 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14760, `female_displayid` = 14762, `male_displayid2` = 14761, `female_displayid2` = 14763 WHERE `entry` = 14730 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14770, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14738 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14772, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14740 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14773, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14741 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 16081, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 14824 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11686, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15218 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15382, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15349 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15389, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15351 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4587, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15363 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11686, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15384 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15463 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15627, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15580 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 13, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15608 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 4590, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 15803 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15961, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16025 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 9013, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16034 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 16937, `female_displayid` = 0, `male_displayid2` = 16938, `female_displayid2` = 0 WHERE `entry` = 16067 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11686, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16137 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 16513, `female_displayid` = 0, `male_displayid2` = 16607, `female_displayid2` = 0 WHERE `entry` = 16145 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 16508, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16146 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 16534, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16156 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10729, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16163 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11396, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16165 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 14706, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16167 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 11404, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16193 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15294, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16194 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15294, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16215 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 15294, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16216 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 10627, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16244 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7898, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16297 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 732, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16390 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 7847, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16983 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 16916, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 16984 AND `expansion` = 1;
UPDATE `creature_properties` SET `male_displayid` = 12956, `female_displayid` = 0, `male_displayid2` = 0, `female_displayid2` = 0 WHERE `entry` = 17598 AND `expansion` = 1;

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('331', '20270101-19_vanilla_creature_models');
