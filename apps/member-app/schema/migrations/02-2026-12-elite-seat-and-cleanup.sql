-- Phase 4: the seat table is called elite_seat, and the old company/product
-- tables go. Old table names appear here only because a rename or drop has to
-- name them. Safe to run more than once.
-- Run as a DB admin:  sudo mariadb < schema/migrations/02-2026-12-elite-seat-and-cleanup.sql
USE `loupi`;

RENAME TABLE IF EXISTS `investor_seat` TO `elite_seat`;
DROP TABLE IF EXISTS `user_has_product`, `product`, `project`;

-- Table grants don't follow a rename or a drop: grant the new name and clear
-- the grants left on the old names.
GRANT SELECT, INSERT, UPDATE, DELETE ON `loupi`.`elite_seat` TO `loupi_club`@`localhost`;
DELETE FROM mysql.tables_priv
 WHERE User = 'loupi_club' AND Host = 'localhost' AND Db = 'loupi'
   AND Table_name IN ('investor_seat', 'user_has_product', 'product', 'project');
FLUSH PRIVILEGES;
