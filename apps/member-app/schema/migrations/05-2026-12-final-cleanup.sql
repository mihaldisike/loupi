-- Phase 8: drop leftovers. The Stripe-era `subscriptions` table (no code uses it)
-- and the `donation` points reason (donations were removed in Phase 5).
-- Run as a DB admin:  sudo mariadb < schema/migrations/05-2026-12-final-cleanup.sql
USE `loupi`;

DROP TABLE IF EXISTS `subscriptions`;
DELETE FROM mysql.tables_priv WHERE User = 'loupi_club' AND Host = 'localhost' AND Db = 'loupi' AND Table_name = 'subscriptions';
FLUSH PRIVILEGES;

-- Refuses (and changes nothing) if a donation row exists; there are none.
ALTER TABLE `points_ledger`
  MODIFY `reason` enum('membership','seat') CHARACTER SET ascii COLLATE ascii_bin NOT NULL;
