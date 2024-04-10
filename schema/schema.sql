SET NAMES utf8;
SET time_zone = '+00:00';
SET foreign_key_checks = 0;
SET sql_mode = 'NO_AUTO_VALUE_ON_ZERO';

SET NAMES utf8mb4;

DROP TABLE IF EXISTS duties;
CREATE TABLE duties (
  id int(11) NOT NULL AUTO_INCREMENT,
  name varchar(255) NOT NULL,
  info text NOT NULL,
  PRIMARY KEY (id),
  UNIQUE KEY name (name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

INSERT INTO duties (id, name, info) VALUES
(1,	'sudosu',	''),
(2,	'sudo',	'Managerial and Decision making staff'),
(3,	'sora',	'Staff Orange - Responsibilities XXL - High level of checking'),
(4,	'sred',	'Staff red - Responsibility XL - Making sure things don\'t go bad during emergencies.'),
(5,	'sgre',	'Staff green - Responsabilities L'),
(6,	'syel',	'Staff Yellow - Responsibility M '),
(7,	'consumer',	'');

DROP TABLE IF EXISTS product;
CREATE TABLE product (
  id int(11) NOT NULL AUTO_INCREMENT,
  name varchar(255) NOT NULL,
  original_name varchar(255) NOT NULL,
  description longtext NOT NULL,
  webpage longtext NOT NULL,
  project_id int(11) NOT NULL,
  status enum('approved','initiated','wip','launched','in renovation') NOT NULL,
  PRIMARY KEY (id),
  KEY project_id (project_id),
  CONSTRAINT product_ibfk_1 FOREIGN KEY (project_id) REFERENCES project (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

INSERT INTO product (id, name, original_name, description, webpage, project_id, status) VALUES
(1,	'istos',	'istós',	'istós is an all-in-one web hosting solution designed to streamline and simplify the entire process of hosting websites, from basic shared hosting to advanced dedicated hosting. It caters to individuals, small businesses, and enterprises, providing a seamless and scalable hosting environment.',	'',	1,	'initiated'),
(2,	'drive',	'Drive',	'tepottheK Drive stands out as a premier destination for both car rental and purchase services, offering a seamless and elevated driving experience. Our commitment to excellence extends beyond transactions, as we invite customers to join the exclusive ttheK Club, enhancing their journey with exclusive perks and benefits.',	'https://tthek.com/products/drive/',	2,	'approved'),
(3,	'diamoni',	'diamoní - διαμονή',	'diamoní handles all it takes to stay and feel as comfortable as possible wherever ttheK can reach. Our goal is to alleviate one of life’s many worries by ensuring you find a place to stay with ease. Let us take care of the details so you can focus on what matters most!',	'https://tthek.com/products/diamoni/',	3,	'approved');

DROP TABLE IF EXISTS project;
CREATE TABLE project (
  id int(11) NOT NULL AUTO_INCREMENT,
  name varchar(255) NOT NULL,
  description text NOT NULL,
  PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;

INSERT INTO project (id, name, description) VALUES
(1,	'digi',	'DigittheK Project - All digital solutions possibile'),
(2,	'tepo',	'TepottheK project - Transport service possibile'),
(3,	'hepo',	'HepottheK Project - Home solutions possible ');

DROP TABLE IF EXISTS user;
CREATE TABLE user (
  id int(11) unsigned NOT NULL AUTO_INCREMENT,
  nome varchar(255) NOT NULL,
  cognome varchar(255) NOT NULL,
  user_level int(10) unsigned NOT NULL DEFAULT 7 COMMENT 'Duties of the user',
  geoname_cid int(10) unsigned NOT NULL COMMENT 'City ID',
  user_type enum('Private','Freelance','Business','Manager') CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT 'Private',
  tax_code varchar(255) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL COMMENT 'P.Iva or Vat code',
  email varchar(255) NOT NULL,
  phone varchar(255) NOT NULL,
  is_verified_email tinyint(4) unsigned NOT NULL DEFAULT 0,
  is_verified_phone tinyint(4) unsigned NOT NULL,
  password varchar(255) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  registered_date int(10) unsigned NOT NULL,
  user_nation varchar(255) NOT NULL COMMENT 'users location country',
  PRIMARY KEY (id),
  UNIQUE KEY email (email)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;


DROP TABLE IF EXISTS user_has_product;
CREATE TABLE user_has_product (
  user_id int(11) NOT NULL,
  product_id int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_520_ci;
