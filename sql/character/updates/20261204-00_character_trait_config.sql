CREATE TABLE IF NOT EXISTS `character_traits` (
  `guid` int unsigned NOT NULL COMMENT 'character guid',
  `config_id` int NOT NULL COMMENT 'unique per character',
  `kind` tinyint unsigned NOT NULL DEFAULT 1 COMMENT '1 combat, 2 profession, 3 generic',
  `subject_id` int NOT NULL DEFAULT 0 COMMENT 'specialization, skill line or trait system, by kind',
  `flags` int NOT NULL DEFAULT 0 COMMENT 'combat only',
  `slot` int NOT NULL DEFAULT 0 COMMENT 'combat only, number of the loadout',
  `name` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`guid`,`config_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Player System';

CREATE TABLE IF NOT EXISTS `character_trait_ranks` (
  `guid` int unsigned NOT NULL COMMENT 'character guid',
  `config_id` int NOT NULL COMMENT 'character_traits.config_id',
  `node_id` int NOT NULL COMMENT 'TraitNode id',
  `choice_id` int NOT NULL COMMENT 'TraitNodeEntry id',
  `ranks` tinyint unsigned NOT NULL DEFAULT 1 COMMENT 'bought ranks',
  PRIMARY KEY (`guid`,`config_id`,`node_id`,`choice_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Player System';

INSERT INTO `character_db_version` (`id`, `LastUpdate`) VALUES ('22', '20261204-00_character_trait_config');
