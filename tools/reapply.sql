-- Drums of War (mod-drums-of-war) 0.7.0 - writes its rows again at the next start of the server
-- Run it on the world database after an update of mod-individual-progression, whose SQL can put some of them back.
-- Characters and finished quests are not touched.

DELETE FROM `updates` WHERE `name` LIKE 'zz\_drums\_of\_war\_%';
