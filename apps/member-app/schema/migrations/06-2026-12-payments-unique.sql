-- Phase 9: one payments row per Paddle transaction, so webhook retries and
-- transaction.paid + transaction.completed can't create two rows.
-- Run as DB admin: sudo mariadb < schema/migrations/06-2026-12-payments-unique.sql
USE `loupi`;
ALTER TABLE `payments` ADD UNIQUE KEY `paymentId` (`paymentId`);
