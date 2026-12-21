-- Phase 7: members ask for a country change with a document; a manager decides.
-- Run as a DB admin:  sudo mariadb < schema/migrations/04-2026-12-country-requests.sql
USE `loupi`;

CREATE TABLE IF NOT EXISTS `country_change_request` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `user_id` int(10) unsigned NOT NULL,
  `from_country` char(2) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `to_country` char(2) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `reason` varchar(1000) NOT NULL,
  `document_name` varchar(255) NOT NULL DEFAULT '' COMMENT 'name of the file as the member sent it',
  `document_type` varchar(100) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '',
  `document_size` int(10) unsigned NOT NULL DEFAULT 0,
  `document_file` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '' COMMENT 'file in data/country-proofs/',
  `document_deleted_at` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'set when the retention period ended',
  `status` enum('uploading','pending','approved','rejected') CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'uploading',
  `created_at` int(10) unsigned NOT NULL,
  `decided_at` int(10) unsigned NOT NULL DEFAULT 0,
  `decided_by` int(10) unsigned NOT NULL DEFAULT 0,
  `decision_note` varchar(1000) NOT NULL DEFAULT '',
  PRIMARY KEY (`id`),
  KEY `user_id` (`user_id`),
  KEY `status` (`status`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

GRANT SELECT, INSERT, UPDATE ON `loupi`.`country_change_request` TO `loupi_club`@`localhost`;
