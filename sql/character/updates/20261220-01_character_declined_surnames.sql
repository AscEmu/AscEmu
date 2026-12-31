ALTER TABLE `character_declinedname`
  ADD COLUMN `genitive_surname` varchar(60) NOT NULL DEFAULT '' AFTER `prepositional`,
  ADD COLUMN `dative_surname` varchar(60) NOT NULL DEFAULT '' AFTER `genitive_surname`,
  ADD COLUMN `accusative_surname` varchar(60) NOT NULL DEFAULT '' AFTER `dative_surname`,
  ADD COLUMN `instrumental_surname` varchar(60) NOT NULL DEFAULT '' AFTER `accusative_surname`,
  ADD COLUMN `prepositional_surname` varchar(60) NOT NULL DEFAULT '' AFTER `instrumental_surname`;

INSERT INTO `character_db_version` (`id`, `LastUpdate`) VALUES ('24', '20261220-01_character_declined_surnames');
