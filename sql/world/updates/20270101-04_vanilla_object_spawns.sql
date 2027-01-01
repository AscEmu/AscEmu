-- Objects of the 1.12 world that were only known from a later expansion on. Most are places where quest items and
-- spells are used. The definitions are of expansion 1, a TBC world reads them too.

INSERT INTO `gameobject_properties` (`entry`, `expansion`,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`)
SELECT `entry`, 1,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`
FROM `gameobject_properties` WHERE `expansion` = 2 AND `entry` IN (
    152583);

INSERT INTO `gameobject_properties` (`entry`, `expansion`,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`)
SELECT `entry`, 1,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`
FROM `gameobject_properties` WHERE `expansion` = 3 AND `entry` IN (
    2705, 3825, 3826, 3827, 3828, 3829, 3830, 3831, 3858, 3859, 3860, 3861, 3863, 3952,
    3953, 3954, 3955, 3956, 3957, 3958, 3959, 3961, 3965, 3966, 20919, 21145, 21146, 21147,
    21148, 21270, 21271, 21752, 32575, 32576, 32577, 32586, 32587, 32588, 32589, 56817, 60967, 60968,
    60969, 60970, 60971, 102414, 103629, 103660, 103708, 103819, 107044, 107045, 107046, 107047, 142171, 142180,
    142700, 142716, 143381, 144013, 144051, 144052, 144056, 144569, 146087, 147278, 147280, 147281, 147524, 147538,
    147784, 147785, 147788, 147789, 147790, 147791, 147794, 147795, 147796, 147797, 147798, 147799, 147816, 147817,
    148422, 148501, 152598, 152604, 152605, 152606, 160464, 161483, 161484, 161519, 161520, 164724, 164738, 164759,
    164760, 164761, 164762, 164763, 164764, 164765, 164766, 164767, 164799, 164892, 165678, 165760, 166807, 172619,
    174824, 174825, 174952, 175295, 175296, 175297, 175299, 175301, 175309, 175333, 175337, 175338, 175371, 175585,
    175622, 176088, 176111, 176118, 176119, 176120, 176121, 176122, 176123, 176124, 176125, 176126, 176127, 176128,
    176129, 176130, 176131, 176132, 176133, 176134, 176135, 176136, 176137, 176138, 176139, 176140, 176141, 176193,
    176453, 176512, 176563, 176564, 176565, 177232, 177306, 177344, 177492, 177528, 177584, 177666, 177744, 177745,
    177748, 177788, 178405, 178439, 178546, 178548, 178550, 178604, 178606, 178608, 178672, 178704, 178706, 178708,
    178709, 178710, 178712, 178713, 178727, 178728, 178729, 178907, 179145, 179146, 179165, 179166, 179167, 179398,
    179399, 179400, 179401, 179402, 179403, 179404, 179417, 179675, 179701, 179746, 180204, 180205, 180343, 180375,
    180505, 180506, 180659, 180673, 180867, 180877, 181046, 181047, 181048, 181049, 181050, 181052, 181059, 181094,
    181096, 181113, 181290, 181371, 181377);

INSERT INTO `gameobject_properties` (`entry`, `expansion`,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`)
SELECT `entry`, 1,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`
FROM `gameobject_properties` WHERE `expansion` = 4 AND `entry` IN (
    4, 129, 12653, 103575, 128972, 160462, 160842, 175328, 175590, 176592, 176750, 177493, 177529, 178124,
    178248, 178644, 178664, 178665, 178673, 178963, 179527, 179530, 179531, 179688, 180525, 180574, 181074, 181088,
    181089, 181090, 181091, 181092, 181093, 181207, 181214, 181375, 181604);

INSERT INTO `gameobject_properties` (`entry`, `expansion`,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`)
SELECT `entry`, 1,
    `type`, `display_id`, `name`, `category_name`, `cast_bar_text`, `UnkStr`, `parameter_0`,
    `parameter_1`, `parameter_2`, `parameter_3`, `parameter_4`, `parameter_5`, `parameter_6`, `parameter_7`,
    `parameter_8`, `parameter_9`, `parameter_10`, `parameter_11`, `parameter_12`, `parameter_13`, `parameter_14`,
    `parameter_15`, `parameter_16`, `parameter_17`, `parameter_18`, `parameter_19`, `parameter_20`, `parameter_21`,
    `parameter_22`, `parameter_23`, `parameter_24`, `parameter_25`, `parameter_26`, `parameter_27`, `parameter_28`,
    `parameter_29`, `parameter_30`, `parameter_31`, `parameter_32`, `size`, `QuestItem1`, `QuestItem2`,
    `QuestItem3`, `QuestItem4`, `QuestItem5`, `QuestItem6`
FROM `gameobject_properties` WHERE `expansion` = 5 AND `entry` IN (
    300011, 300065);

-- Objects of the 1.12 world that only had spawns for later expansions: places where quest items and spells are used,
-- quest objects, and the ore, herbs and chests missing from areas with too few of them.
-- The rows are copied for expansion 1, the spawns of the other expansions stay as they are.

INSERT INTO `gameobject_spawns` (`id`, `min_expansion`, `max_expansion`, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, `timeline_mask`)
SELECT `id`, 1, 1, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, 1
FROM `gameobject_spawns` WHERE `min_expansion` = 1 AND `timeline_mask` = 4 AND `id` IN (
    735652, 735946, 736851, 737945, 738045);

INSERT INTO `gameobject_spawns` (`id`, `min_expansion`, `max_expansion`, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, `timeline_mask`)
SELECT `id`, 1, 1, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, 1
FROM `gameobject_spawns` WHERE `min_expansion` = 2 AND `timeline_mask` = 1 AND `id` IN (
    2913, 2921, 3168, 3893, 5391, 5729, 7949, 8052, 71001, 601031, 603517, 605112, 605286, 614169,
    620351, 622947, 623515, 633276, 637000);

INSERT INTO `gameobject_spawns` (`id`, `min_expansion`, `max_expansion`, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, `timeline_mask`)
SELECT `id`, 1, 1, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, 1
FROM `gameobject_spawns` WHERE `min_expansion` = 3 AND `timeline_mask` = 1 AND `id` IN (
    3938, 5380, 6974, 6991, 6995, 7009, 8682, 11028, 11411, 11425, 11470, 11499, 13269, 13411,
    13412, 13413, 13417, 14218, 14219, 14220, 14221, 14222, 14223, 15948, 16756, 19644, 20274, 20504,
    20662, 20872, 29729, 29735, 32160, 32182, 32688, 32930, 32931, 32932, 32933, 34182, 42787, 45232,
    45256, 45925, 47648, 48020, 48038, 48055, 48250, 49549, 50101, 50133, 50140, 50152, 60010, 62291,
    63722, 64026, 74827, 74831, 74862, 74866, 74886, 86082, 86473, 86474, 87174, 99845, 99846, 99847,
    99848, 99862, 99863, 99864, 99866, 99869, 99870, 99871, 99875, 99876, 99877, 99878, 99879, 99880,
    99881, 99882, 99883, 99884, 99890, 99891, 99893, 99895, 99896, 99897, 99899, 99901, 99902, 99904,
    99905, 99906, 99991, 99992, 99993, 99994, 99995, 99998, 107486, 107490, 107494, 107501, 107518, 107519,
    107525, 107526, 107530, 120475, 120613);

INSERT INTO `gameobject_spawns` (`id`, `min_expansion`, `max_expansion`, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, `timeline_mask`)
SELECT `id`, 1, 1, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, 1
FROM `gameobject_spawns` WHERE `min_expansion` = 5 AND `timeline_mask` = 1 AND `id` IN (
    659161, 659162);

INSERT INTO `gameobject_spawns` (`id`, `min_expansion`, `max_expansion`, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, `timeline_mask`)
SELECT `id`, 1, 1, `entry`, `map`, `phase`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `state`, `event_entry`, 1
FROM `gameobject_spawns` WHERE `min_expansion` = 6 AND `timeline_mask` = 1 AND `id` IN (
    674096);

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('316', '20270101-04_vanilla_object_spawns');
