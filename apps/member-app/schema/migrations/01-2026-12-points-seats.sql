-- Phase 2: points ledger and multi-seat Elite Seats.
-- Run once as a DB admin:  sudo mariadb < schema/migrations/01-2026-12-points-seats.sql
USE `loupi`;

-- Append-only points ledger. `ref` is unique, so replaying a Paddle webhook
-- (same transaction + line) never awards points twice.
CREATE TABLE IF NOT EXISTS `points_ledger` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `user_id` int(10) unsigned NOT NULL,
  `delta` int(11) NOT NULL,
  `reason` enum('membership','donation','seat') CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `ref` varchar(128) CHARACTER SET ascii COLLATE ascii_bin NOT NULL COMMENT 'Paddle txn id + line, e.g. txn_01h...:seat',
  `created_at` int(10) unsigned NOT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `ref` (`ref`),
  KEY `user_id` (`user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

-- One row per seat; a member may hold several, each tied to the paying transaction.
-- Two statements: IF NOT EXISTS in one ALTER would still see the old UNIQUE `user_id`.
ALTER TABLE `investor_seat`
  DROP INDEX IF EXISTS `user_id`,
  ADD COLUMN IF NOT EXISTS `paddle_txn` varchar(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '' AFTER `amount_eur`;
ALTER TABLE `investor_seat`
  ADD KEY IF NOT EXISTS `user_id` (`user_id`),
  ADD KEY IF NOT EXISTS `paddle_txn` (`paddle_txn`);

-- The ledger is append-only for the app: no UPDATE or DELETE.
GRANT SELECT, INSERT ON `loupi`.`points_ledger` TO `loupi_club`@`localhost`;
