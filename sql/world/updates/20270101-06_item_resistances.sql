-- Resistances of items, stored by the numbers the server and the clients use for them:
-- 51 fire, 52 frost, 53 holy, 54 shadow, 55 nature, 56 arcane.
-- They were stored as 51 arcane, 52 nature, 54 frost, 55 fire, 56 shadow.
-- Two steps, because an item with two resistances would hold the same number twice in between.
UPDATE `item_properties_stats` SET `type` = `type` + 100 WHERE `type` IN (51, 52, 54, 55, 56) AND `expansion` < 5;

UPDATE `item_properties_stats` SET `type` = CASE `type`
    WHEN 151 THEN 56
    WHEN 152 THEN 55
    WHEN 154 THEN 52
    WHEN 155 THEN 51
    WHEN 156 THEN 54
    ELSE `type` END
WHERE `type` IN (151, 152, 154, 155, 156) AND `expansion` < 5;

INSERT INTO `world_db_version` (`id`, `LastUpdate`) VALUES ('318', '20270101-06_item_resistances');
