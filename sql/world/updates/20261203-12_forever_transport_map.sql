-- 2 forever transports without a passenger map
UPDATE `gameobject_properties` SET `parameter_6` = 0 WHERE `expansion` = 100 AND `entry` IN (631278, 644609) AND `parameter_6` = -1;

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('308', '20261203-12_forever_transport_map');
