-- The pet trainers of a Vanilla server teach hunters what their pets can learn. The hunter passes it on to the pet
-- with Beast Training. The 2.x client has no teaching spells for them, there the trainer gives the ability itself.
INSERT INTO `trainer_properties_spellset` (`id`, `min_expansion`, `max_expansion`, `cast_spell`, `learn_spell`,
    `spellcost`, `reqspell`, `reqskill`, `reqskillvalue`, `reqlevel`) VALUES
    (3093,1,1,24533,0,10,0,0,0,10), (3093,1,1,24534,0,120,0,0,0,12), (3093,1,1,24535,0,400,0,0,0,18),
    (3093,1,1,24536,0,1400,0,0,0,24), (3093,1,1,24537,0,1600,0,0,0,30), (3093,1,1,24538,0,2800,0,0,0,36),
    (3093,1,1,24539,0,4800,0,0,0,42), (3093,1,1,24540,0,6400,0,0,0,48), (3093,1,1,24541,0,8400,0,0,0,54),
    (3093,1,1,24636,0,10000,0,0,0,60), (3093,1,1,15147,0,440,0,0,0,20), (3093,1,1,15148,0,1600,0,0,0,30),
    (3093,1,1,15149,0,3600,0,0,0,40), (3093,1,1,15150,0,7200,0,0,0,50), (3093,1,1,15151,0,10000,0,0,0,60),
    (3093,1,1,24442,0,440,0,0,0,20), (3093,1,1,24468,0,1600,0,0,0,30), (3093,1,1,24470,0,3600,0,0,0,40),
    (3093,1,1,24472,0,7200,0,0,0,50), (3093,1,1,24473,0,440,0,0,0,20), (3093,1,1,24481,0,1600,0,0,0,30),
    (3093,1,1,24484,0,3600,0,0,0,40), (3093,1,1,24485,0,7200,0,0,0,50), (3093,1,1,24518,0,440,0,0,0,20),
    (3093,1,1,24517,0,440,0,0,0,20), (3093,1,1,24519,0,440,0,0,0,20), (3093,1,1,24520,0,1600,0,0,0,30),
    (3093,1,1,24521,0,3600,0,0,0,40), (3093,1,1,24522,0,7200,0,0,0,50), (3093,1,1,24523,0,1600,0,0,0,30),
    (3093,1,1,24524,0,3600,0,0,0,40), (3093,1,1,24525,0,7200,0,0,0,50), (3093,1,1,24526,0,1600,0,0,0,30),
    (3093,1,1,24527,0,3600,0,0,0,40), (3093,1,1,24528,0,7200,0,0,0,50), (3093,1,1,24548,0,10,0,0,0,10),
    (3093,1,1,24563,0,120,0,0,0,12), (3093,1,1,24565,0,400,0,0,0,18), (3093,1,1,24566,0,1400,0,0,0,24),
    (3093,1,1,24567,0,1600,0,0,0,30), (3093,1,1,24568,0,2800,0,0,0,36), (3093,1,1,24569,0,4800,0,0,0,42),
    (3093,1,1,24570,0,6400,0,0,0,48), (3093,1,1,24633,0,8400,0,0,0,54), (3093,1,1,24634,0,10000,0,0,0,60),
    (3093,2,2,0,4195,10,0,0,0,10), (3093,2,2,0,4196,120,0,0,0,12), (3093,2,2,0,4197,400,0,0,0,18),
    (3093,2,2,0,4198,1400,0,0,0,24), (3093,2,2,0,4199,1600,0,0,0,30), (3093,2,2,0,4200,2800,0,0,0,36),
    (3093,2,2,0,4201,4800,0,0,0,42), (3093,2,2,0,4202,6400,0,0,0,48), (3093,2,2,0,5048,8400,0,0,0,54),
    (3093,2,2,0,5049,10000,0,0,0,60), (3093,2,2,0,14923,440,0,0,0,20), (3093,2,2,0,14924,1600,0,0,0,30),
    (3093,2,2,0,14925,3600,0,0,0,40), (3093,2,2,0,14926,7200,0,0,0,50), (3093,2,2,0,14927,10000,0,0,0,60),
    (3093,2,2,0,24440,440,0,0,0,20), (3093,2,2,0,24441,1600,0,0,0,30), (3093,2,2,0,24463,3600,0,0,0,40),
    (3093,2,2,0,24464,7200,0,0,0,50), (3093,2,2,0,24475,440,0,0,0,20), (3093,2,2,0,24476,1600,0,0,0,30),
    (3093,2,2,0,24477,3600,0,0,0,40), (3093,2,2,0,24478,7200,0,0,0,50), (3093,2,2,0,24490,440,0,0,0,20),
    (3093,2,2,0,24494,440,0,0,0,20), (3093,2,2,0,24495,440,0,0,0,20), (3093,2,2,0,24508,1600,0,0,0,30),
    (3093,2,2,0,24509,3600,0,0,0,40), (3093,2,2,0,24510,7200,0,0,0,50), (3093,2,2,0,24511,1600,0,0,0,30),
    (3093,2,2,0,24512,3600,0,0,0,40), (3093,2,2,0,24513,7200,0,0,0,50), (3093,2,2,0,24514,1600,0,0,0,30),
    (3093,2,2,0,24515,3600,0,0,0,40), (3093,2,2,0,24516,7200,0,0,0,50), (3093,2,2,0,24547,10,0,0,0,10),
    (3093,2,2,0,24556,120,0,0,0,12), (3093,2,2,0,24557,400,0,0,0,18), (3093,2,2,0,24558,1400,0,0,0,24),
    (3093,2,2,0,24559,1600,0,0,0,30), (3093,2,2,0,24560,2800,0,0,0,36), (3093,2,2,0,24561,4800,0,0,0,42),
    (3093,2,2,0,24562,6400,0,0,0,48), (3093,2,2,0,24631,8400,0,0,0,54), (3093,2,2,0,24632,10000,0,0,0,60);

INSERT INTO `trainer_properties`
SELECT `entry`, 1, `required_skill`, `required_skillvalue`, `req_class`, `RequiredRace`, `RequiredReputation`,
    `RequiredReputationValue`, `trainer_type`, `trainer_ui_window_message`, `can_train_gossip_textid`,
    `cannot_train_gossip_textid`, 3093, `can_train_max_level`, `can_train_min_skill_value`,
    `can_train_max_skill_value`, `comment`
FROM `trainer_properties` WHERE `expansion` = 100 AND `entry` IN (
    543, 2878, 2879, 3306, 3545, 3620, 3622, 3624, 3688, 3698, 4320, 10086, 10088, 10089, 10090);

-- riding trainers teach their own race, others only when exalted with it
UPDATE `trainer_properties` SET `RequiredRace` = 1, `RequiredReputation` = 72, `RequiredReputationValue` = 42000
    WHERE `entry` = 4732 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 2, `RequiredReputation` = 76, `RequiredReputationValue` = 42000
    WHERE `entry` = 4752 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 3, `RequiredReputation` = 47, `RequiredReputationValue` = 42000
    WHERE `entry` = 4772 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 4, `RequiredReputation` = 69, `RequiredReputationValue` = 42000
    WHERE `entry` = 4753 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 5, `RequiredReputation` = 68, `RequiredReputationValue` = 42000
    WHERE `entry` = 4773 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 6, `RequiredReputation` = 81, `RequiredReputationValue` = 42000
    WHERE `entry` = 3690 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 7, `RequiredReputation` = 54, `RequiredReputationValue` = 42000
    WHERE `entry` = 7954 AND `expansion` = 1;
UPDATE `trainer_properties` SET `RequiredRace` = 8, `RequiredReputation` = 530, `RequiredReputationValue` = 42000
    WHERE `entry` = 7953 AND `expansion` = 1;

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('321', '20270101-09_vanilla_pet_trainers');
