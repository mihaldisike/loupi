-- Adminer 4.8.1 MySQL 11.2.3-MariaDB dump

SET NAMES utf8;
SET time_zone = '+00:00';
SET foreign_key_checks = 0;
SET sql_mode = 'NO_AUTO_VALUE_ON_ZERO';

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

INSERT INTO `duty` (`id`, `name`, `info`) VALUES
(1,	'sudosu',	'Roy'),
(2,	'sudo',	'Managerial and Decision making staff'),
(3,	'sOrange',	'Staff Orange - Responsibilities XXL - High level of checking'),
(4,	'sRed',	'Staff red - Responsibility XL - Making sure things don\'t go bad during emergencies.'),
(5,	'sGreen',	'Staff green - Responsabilities L'),
(6,	'sYellow',	'Staff Yellow - Responsibility M '),
(7,	'consumer',	'regular user');

CREATE TABLE `product` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(255) NOT NULL,
  `original_name` varchar(255) NOT NULL,
  `description` longtext NOT NULL,
  `webpage` longtext NOT NULL,
  `project_id` int(11) NOT NULL,
  `status` enum('approved','initiated','wip','launched','in renovation') NOT NULL,
  PRIMARY KEY (`id`),
  KEY `project_id` (`project_id`),
  CONSTRAINT `product_ibfk_1` FOREIGN KEY (`project_id`) REFERENCES `project` (`id`)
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
  `type` enum('Private','Freelance','Business','Manager') CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'Private',
  `tax_code` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL COMMENT 'P.Iva or Vat code',
  `email` varchar(255) NOT NULL,
  `phone` varchar(255) NOT NULL,
  `enabled` tinyint(3) unsigned NOT NULL DEFAULT 0 COMMENT 'we might want to disable some users...',
  `notes` mediumtext NOT NULL,
  `is_verified_email` tinyint(4) unsigned NOT NULL DEFAULT 0,
  `is_verified_phone` tinyint(4) unsigned NOT NULL DEFAULT 0,
  `hashed` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `hashedOTP` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `otpRecoveryCodes` text CHARACTER SET ascii COLLATE ascii_bin NOT NULL COMMENT 'jsonArray, it''s presence imply the otp got verified',
  `registered` int(10) unsigned NOT NULL,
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


-- 2024-04-10 16:57:43
