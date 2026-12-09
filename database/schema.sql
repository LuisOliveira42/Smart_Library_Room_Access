-- Smart Library Room Access - SQLite schema (one room)
-- Create the database file with:
--   sqlite3 library.db < schema.sql
-- and copy library.db to the Raspberry Pi (/root/library.db).

PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS users (
    student_number INTEGER PRIMARY KEY,
    card_id        TEXT    NOT NULL UNIQUE
);

CREATE TABLE IF NOT EXISTS reservations (
    begin_time     INTEGER PRIMARY KEY,          -- Unix time, full hour
    student_number INTEGER NOT NULL REFERENCES users(student_number)
);

CREATE TABLE IF NOT EXISTS access_records (
    record_id      INTEGER PRIMARY KEY AUTOINCREMENT,
    student_number INTEGER NOT NULL REFERENCES users(student_number),
    access_time    INTEGER NOT NULL              -- Unix time
);

-- Test users (replace the card IDs with the UIDs of your test cards,
-- as printed by the RFID test program).
INSERT OR IGNORE INTO users (student_number, card_id) VALUES (1111, 'A1B2C3D4');
INSERT OR IGNORE INTO users (student_number, card_id) VALUES (2222, '11223344');
