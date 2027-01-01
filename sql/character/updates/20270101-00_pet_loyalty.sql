ALTER TABLE `playerpets`
    ADD COLUMN `loyalty` tinyint unsigned NOT NULL DEFAULT 1 COMMENT 'loyalty level of hunter pets in 1.x and 2.x, 1 to 6',
    ADD COLUMN `loyalty_points` int NOT NULL DEFAULT 0 COMMENT 'loyalty won or lost since the last level';

INSERT INTO `character_db_version` (`id`, `LastUpdate`) VALUES ('25', '20270101-00_pet_loyalty');
