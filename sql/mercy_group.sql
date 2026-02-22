
DROP TABLE IF EXISTS mercy_group;
CREATE TABLE IF NOT EXISTS mercy_group (
	charid INT4 unsigned NOT NULL,
	dropid INT2 unsigned NOT NULL,
	igroup INT2 unsigned NOT NULL,
	progress INT2 unsigned NOT NULL,
	last_update INT8 unsigned NOT NULL,
	PRIMARY KEY (charid, dropid, igroup)
);
