
DROP TABLE IF EXISTS mercy_synth;
CREATE TABLE IF NOT EXISTS mercy_synth (
	charid INT4 unsigned NOT NULL,
	itemid INT2 unsigned NOT NULL,
	qty INT2 unsigned NOT NULL,
	progress INT2 unsigned NOT NULL,
	last_update INT8 unsigned NOT NULL,
	PRIMARY KEY (charid, itemid, qty)
);

