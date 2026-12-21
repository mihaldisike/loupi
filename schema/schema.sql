CREATE DATABASE `loupi` /*!40100 DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci */;
USE `loupi`;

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
  KEY `project_id` (`project_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

INSERT INTO `product` (`id`, `name`, `original_name`, `description`, `webpage`, `project_id`, `status`) VALUES
(1,	'istos',	'istós',	'istós is an all-in-one web hosting solution designed to streamline and simplify the entire process of hosting websites, from basic shared hosting to advanced dedicated hosting. It caters to individuals, small businesses, and enterprises, providing a seamless and scalable hosting environment.',	'',	1,	'initiated'),
(2,	'drive',	'Drive',	'Drive stands out as a premier destination for both car rental and purchase services, offering a seamless and elevated driving experience. Our commitment to excellence extends beyond transactions, as we invite customers to join the Loupi Club, enhancing their journey with exclusive perks and benefits.',	'https://tthek.com/products/drive/',	2,	'approved'),
(3,	'diamoni',	'diamoní - διαμονή',	'diamoní handles all it takes to stay and feel as comfortable as possible wherever the Loupi Club can reach. Our goal is to alleviate one of life’s many worries by ensuring you find a place to stay with ease. Let us take care of the details so you can focus on what matters most!',	'https://tthek.com/products/diamoni/',	3,	'approved');

CREATE TABLE `project` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `name` varchar(255) NOT NULL,
  `description` text NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

INSERT INTO `project` (`id`, `name`, `description`) VALUES
(1,	'digi',	'Digi - digital solutions by the Loupi Club'),
(2,	'tepo',	'Tepo - transport by the Loupi Club'),
(3,	'hepo',	'Hepo - homes by the Loupi Club');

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
  `country` char(2) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '' COMMENT 'ISO country chosen at signup',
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
  `stripeSubscriptionId` varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `stripeNextInvoice` int(10) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  UNIQUE KEY `email` (`email`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

INSERT INTO `user` (`id`, `name`, `surname`, `duty`, `geoname_cid`, `geoname_cid_temporary`, `type`, `tax_code`, `email`, `phone`, `status`, `notes`, `is_verified_email`, `is_verified_phone`, `subscriptionValidUntil`, `strypeSubscriptionStatus`, `hashed`, `is_verified_OTP`, `registered`, `stripeCustomerId`, `stripeSubscriptionId`, `stripeNextInvoice`) VALUES
(3,	'',	'',	1,	3176589,	0,	'Manager',	NULL,	'admin@seisho.us',	'',	'enabled',	'',	1,	0,	1728942809,	'active',	'GeY3SwqhvnYoxps9xwS1gMkLl3srXa91wHw14h1YWfMwK2eJ6Ga1Uz_ZM4Vs',	1,	1712767766,	'cus_QqlROJq2qtKr7d',	'sub_1Pz3uHI5NdLwf5WmVZNNlUly',	0);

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

CREATE TABLE `payments` (
  `id` int(11) NOT NULL AUTO_INCREMENT,
  `userId` int(11) unsigned NOT NULL,
  `paymentId` varchar(255) NOT NULL,
  `amount` float NOT NULL,
  `ts` int(10) unsigned NOT NULL,
  `status` enum('failed','complete') NOT NULL,
  `response` longtext NOT NULL,
  PRIMARY KEY (`id`),
  KEY `userId` (`userId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

CREATE TABLE `cache` (
  `keyName` varchar(190) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `value` mediumtext NOT NULL,
  `createdAt` int(10) unsigned NOT NULL,
  `expireAt` bigint(20) unsigned NOT NULL,
  PRIMARY KEY (`keyName`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

-- One row per Elite Seat; a member may hold several (see class/eliteseat).
CREATE TABLE `investor_seat` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `user_id` int(10) unsigned NOT NULL,
  `amount_eur` int(10) unsigned NOT NULL DEFAULT 1000,
  `paddle_txn` varchar(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '',
  `bought_at` int(10) unsigned NOT NULL,
  PRIMARY KEY (`id`),
  KEY `user_id` (`user_id`),
  KEY `paddle_txn` (`paddle_txn`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

-- Append-only points ledger (class/points). `ref` makes webhook replays idempotent.
CREATE TABLE `points_ledger` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `user_id` int(10) unsigned NOT NULL,
  `delta` int(11) NOT NULL,
  `reason` enum('membership','donation','seat') CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `ref` varchar(128) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `created_at` int(10) unsigned NOT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `ref` (`ref`),
  KEY `user_id` (`user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;
