CREATE TABLE IF NOT EXISTS `character_declinedname` (
  `guid` int unsigned NOT NULL COMMENT 'character guid',
  `genitive` varchar(60) NOT NULL DEFAULT '',
  `dative` varchar(60) NOT NULL DEFAULT '',
  `accusative` varchar(60) NOT NULL DEFAULT '',
  `instrumental` varchar(60) NOT NULL DEFAULT '',
  `prepositional` varchar(60) NOT NULL DEFAULT '',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='Character declined names';

INSERT INTO `character_db_version` (`id`, `LastUpdate`) VALUES ('23', '20261220-00_character_declined_names');
