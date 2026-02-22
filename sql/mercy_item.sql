
DROP TABLE IF EXISTS mercy_item;
CREATE TABLE IF NOT EXISTS mercy_item (
	charid INT4 unsigned NOT NULL,
	itemid INT2 unsigned NOT NULL,
	progress INT2 unsigned NOT NULL,
	last_update INT8 unsigned NOT NULL,
	PRIMARY KEY (charid, itemid)
);

