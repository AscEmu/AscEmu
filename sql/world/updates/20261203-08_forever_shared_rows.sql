-- 379 ai script rows of creatures the forever world has too
UPDATE `creature_ai_scripts` SET `timeline_mask` = 5 WHERE `timeline_mask` = 1 AND `min_expansion` <= 1 AND `max_expansion` >= 1 AND `entry` IN (639,1853,2529,2748,3654,3669,3670,3671,3673,3674,3840,3853,3855,3857,3861,3863,3864,3866,3868,3872,3873,3875,3877,3974,3975,3976,3977,3983,4542,4543,4831,4832,4854,5775,6487,6906,6910,7228,7291,7354,7355,7356,7357,7358,8567,8929,8983,9016,9017,9018,9019,9024,9025,9028,9029,9031,9032,9033,9056,9156,9196,9236,9237,9319,9502,9537,9568,9736,9816,9938,10220,10339,10363,10429,10430,10432,10502,10503,10504,10505,10507,10508,10584,10596,10901,11261,11318,11319,11320,11321,11322,11323,11324,11441,11444,11450,11486,11487,11488,11489,11490,11496,11501,11517,11518,11519,11520,11658,11659,11661,11666,11667,11668,11669,11671,11673,11981,11982,11983,11988,12017,12056,12057,12076,12099,12100,12101,12118,12119,12201,12225,12236,12237,12258,12259,12264,12459,12463,12465,12467,12876,13020,13197,13280,13282,13601,13996,14321,14323,14324,14325,14326,14327,14354,14396,14491,14601);

-- 25 events the forever world has too
UPDATE `gameevent_properties` SET `timeline_mask` = 5 WHERE `timeline_mask` = 1 AND `min_expansion` <= 1 AND `max_expansion` >= 1 AND `entry` IN (1,2,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,22,25,27,28,29,30,52,62);

-- 8 transports the forever world has too
UPDATE `transport_data` SET `timeline_mask` = 5 WHERE `timeline_mask` = 1 AND `min_expansion` <= 1 AND `max_expansion` >= 1 AND `entry` IN (20808,164871,175080,176231,176244,176310,176495,177233);

-- 2 forever transports
REPLACE INTO `transport_data` (`entry`,`min_expansion`,`max_expansion`,`name`,`timeline_mask`) VALUES
(631278,1,1,'Lordamere Lake, Eastern Kingdoms and Zephras Isle ("Dalaran Skycutter")',4),
(644609,1,1,'Mulgore, Kalimdor and Zephras Isle ("Mulgore Skycutter")',4);

-- 5 recall points of the forever maps
REPLACE INTO `recall` (`id`,`min_expansion`,`max_expansion`,`name`,`MapId`,`positionX`,`positionY`,`positionZ`,`Orientation`,`timeline_mask`) VALUES
(6810,1,1,'Zephras',2991,4088.6,1848.9,976.3,0,4),
(6811,1,1,'HallOfThanes',3065,201.4,-220.2,489.183,2.0221,4),
(6812,1,1,'RuinsOfLordaeron',2999,1478.19,33.813,-61.609,1.3615,4),
(6813,1,1,'ZephrasInn',2991,3354.25,1839.38,827.806,0,4),
(6814,1,1,'ZephrasSouthInn',2991,2264,771.375,678.006,0,4);

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('304', '20261203-08_forever_shared_rows');
