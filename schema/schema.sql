-- Adminer 4.8.1 MySQL 11.2.2-MariaDB dump

SET NAMES utf8;
SET time_zone = '+00:00';
SET foreign_key_checks = 0;

SET NAMES utf8mb4;

CREATE TABLE `alias` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `domain` varchar(255) NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


CREATE TABLE `alias_has_domain` (
  `aliasId` int(11) NOT NULL,
  `domainId` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


CREATE TABLE `backups` (
  `id` int(11) unsigned NOT NULL AUTO_INCREMENT,
  `containerId` int(11) NOT NULL,
  `startTs` int(11) unsigned NOT NULL,
  `endTs` int(11) unsigned NOT NULL,
  `sizeDB` bigint(20) unsigned NOT NULL,
  `sizeWWW` bigint(20) unsigned NOT NULL,
  `log` mediumtext NOT NULL,
  PRIMARY KEY (`id`),
  KEY `containerId` (`containerId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


CREATE TABLE `cache` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `keyName` varchar(255) NOT NULL,
  `value` mediumtext NOT NULL,
  `createdAt` int(10) unsigned NOT NULL,
  `expireAt` bigint(20) unsigned NOT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `key` (`keyName`),
  KEY `expireAt` (`expireAt`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


CREATE TABLE `containers` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `domain` varchar(255) NOT NULL,
  `ip` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `phpv` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `script` enum('Wordpress','PHP','Git','Custom','Roundcube') CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `suseVersion` varchar(255) DEFAULT NULL,
  `language` varchar(255) DEFAULT NULL,
  `containerFingerprint` varchar(255) NOT NULL,
  `demodomain` varchar(255) NOT NULL,
  `repolink` varchar(4096) NOT NULL,
  `status` enum('initiated','creating','paused','running','creationError') CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `doNotShow` tinyint(4) NOT NULL DEFAULT 0 COMMENT 'webmail for example is not normally shown to be managed',
  `creationLog` mediumtext DEFAULT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `domain` (`domain`),
  UNIQUE KEY `ip` (`ip`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


CREATE TABLE `lxdLog` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `ts` decimal(19,9) unsigned NOT NULL,
  `type` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `level` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `class` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `context` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `operation` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `message` mediumtext CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `description1` mediumtext CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `description2` mediumtext CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `status` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `command` mediumtext CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `error` mediumtext CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `container` varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `raw` longtext CHARACTER SET utf8mb4 COLLATE utf8mb4_bin NOT NULL,
  PRIMARY KEY (`id`),
  KEY `ts` (`ts`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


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


CREATE TABLE `users` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `email` varchar(255) NOT NULL,
  `hashed` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `crypt` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'htaccess does not support pepper, so we just store here...',
  `enabled` tinyint(3) unsigned NOT NULL DEFAULT 1,
  `level` enum('client','manager','admin') CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'client',
  PRIMARY KEY (`id`),
  UNIQUE KEY `email` (`email`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


CREATE TABLE `user_has_container` (
  `userId` int(11) NOT NULL,
  `containerId` int(11) NOT NULL,
  UNIQUE KEY `userId_containerId` (`userId`,`containerId`),
  KEY `containerId` (`containerId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;


CREATE TABLE `user_has_container_view` (`userId` int(11), `email` varchar(255), `containerId` int(11), `domain` varchar(255));


DROP TABLE IF EXISTS `user_has_container_view`;
CREATE ALGORITHM=UNDEFINED SQL SECURITY DEFINER VIEW `user_has_container_view` AS select `uhc`.`userId` AS `userId`,`u`.`email` AS `email`,`uhc`.`containerId` AS `containerId`,`c`.`domain` AS `domain` from ((`users` `u` left join `user_has_container` `uhc` on(`uhc`.`userId` = `u`.`id`)) left join `containers` `c` on(`c`.`id` = `uhc`.`containerId`));

-- 2024-02-08 16:44:32
