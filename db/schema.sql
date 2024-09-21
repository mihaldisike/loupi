-- Adminer 4.8.4-dev MySQL 11.2.3-MariaDB dump

SET NAMES utf8;
SET time_zone = '+00:00';
SET foreign_key_checks = 0;

SET NAMES utf8mb4;

CREATE DATABASE `ttheKClub` /*!40100 DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci */;
USE `ttheKClub`;

CREATE TABLE `duty` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(255) NOT NULL,
  `info` text NOT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `name` (`name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


CREATE TABLE `product` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(255) NOT NULL,
  `original_name` varchar(255) NOT NULL,
  `description` longtext NOT NULL,
  `webpage` longtext NOT NULL,
  `project_id` int(11) NOT NULL,
  `status` enum('approved','initiated','wip','launched','in renovation') NOT NULL,
  PRIMARY KEY (`id`),
  KEY `project_id` (`project_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


CREATE TABLE `project` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(255) NOT NULL,
  `description` text NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


CREATE TABLE `user` (
  `id` int(11) unsigned NOT NULL AUTO_INCREMENT,
  `name` varchar(255) NOT NULL,
  `surname` varchar(255) NOT NULL,
  `duty` tinyint(3) unsigned NOT NULL DEFAULT 7 COMMENT 'Duties of the user',
  `geoname_cid` int(10) unsigned NOT NULL COMMENT 'City ID',
  `geoname_cid_temporary` int(10) unsigned NOT NULL DEFAULT 0,
  `type` enum('Private','Freelance','Business','Manager') CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'Private' COMMENT 'Manager = manager of this platform, check duty for which level',
  `tax_code` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL COMMENT 'P.Iva or Vat code',
  `email` varchar(255) NOT NULL,
  `phone` varchar(255) NOT NULL,
  `status` enum('enabled','pending','suspended') DEFAULT 'enabled' COMMENT 'we might want to disable some users...',
  `notes` mediumtext NOT NULL,
  `is_verified_email` tinyint(4) unsigned NOT NULL DEFAULT 0,
  `is_verified_phone` tinyint(4) unsigned NOT NULL DEFAULT 0,
  `subscriptionValidUntil` int(10) unsigned NOT NULL DEFAULT 0 COMMENT 'this will be managed by another tool that once in a while interacts with stripe',
  `strypeSubscriptionStatus` enum('notActive','active') CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'notActive',
  `hashed` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `is_verified_OTP` tinyint(3) unsigned NOT NULL DEFAULT 0,
  `registered` int(10) unsigned NOT NULL,
  `stripeCustomerId` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `stripeNextInvoice` int(10) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  UNIQUE KEY `email` (`email`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


CREATE TABLE `userAuditTrail` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `userId` int(10) unsigned NOT NULL,
  `ts` int(10) unsigned NOT NULL,
  `ip` tinytext CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `ua` tinytext CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `action` mediumtext NOT NULL,
  `error` enum('invalidState','ok','ipMismatch','userIdDoesNotExists','invalidEmail','invalidPassword','emailAlreadyExists','invalidSession','privilegeError') CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


CREATE TABLE `user_has_product` (
  `user_id` int(11) NOT NULL,
  `product_id` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


-- 2024-09-21 23:20:19
