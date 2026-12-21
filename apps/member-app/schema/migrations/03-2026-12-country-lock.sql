-- Phase 6: a member's country can't change by accident. Only CountryLock::change()
-- (top admin, with a reason in the audit trail) sets @loupi_country_change first.
-- Run as a DB admin:  sudo mariadb < schema/migrations/03-2026-12-country-lock.sql
USE `loupi`;

DROP TRIGGER IF EXISTS `user_country_locked`;
DELIMITER //
CREATE TRIGGER `user_country_locked` BEFORE UPDATE ON `user` FOR EACH ROW
BEGIN
    IF NOT (NEW.`country` <=> OLD.`country`) AND COALESCE(@loupi_country_change, 0) <> 1 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'user.country is locked; only the admin country change may alter it';
    END IF;
END//
DELIMITER ;
