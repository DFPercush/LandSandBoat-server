DROP TABLE IF EXISTS mercy_dedup;
CREATE TABLE IF NOT EXISTS mercy_dedup (
    charid int(10) unsigned NOT NULL,
    dropid int(5) unsigned NOT NULL,
    igroup int(5) unsigned NOT NULL,
    droptype tinyint(2) unsigned NOT NULL,
    itemid smallint(5) unsigned NOT NULL,
	obtained_count int(10) unsigned NOT NULL,
	last_update bigint unsigned NOT NULL,
	PRIMARY KEY (charid, dropid, igroup, droptype, itemid)
);


