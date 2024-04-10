CREATE DATABASE runnable;
CREATE TABLE runnable.`runnable` (
        `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
        `operationCode` varchar(65000) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
        `lastRun` int(10) unsigned NOT NULL,
        `coolDown` int(10) unsigned NOT NULL DEFAULT 0,
        `orario` datetime GENERATED ALWAYS AS (from_unixtime(`lastRun`)) VIRTUAL,
        PRIMARY KEY (`id`),
KEY `lastRun` (`lastRun`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8; 
