-- Smart Library Room Access database. Create with: sqlite3 library.db < schema.sql
-- then copy library.db to the Raspberry Pi (/root/library.db).

-- Students and the card each one uses
CREATE TABLE users (
    student_number INTEGER PRIMARY KEY,   -- student number
    card_id        TEXT NOT NULL UNIQUE   -- card UID in hex, e.g. A1B2C3D4
);

-- Room reservations: one student per hour (begin_time is the key, so no overlaps)
CREATE TABLE reservations (
    begin_time     INTEGER PRIMARY KEY,   -- Unix time of a full hour
    student_number INTEGER NOT NULL REFERENCES users(student_number)
);

-- Granted entries into the room
CREATE TABLE access_records (
    record_id      INTEGER PRIMARY KEY AUTOINCREMENT,
    student_number INTEGER NOT NULL REFERENCES users(student_number),
    access_time    INTEGER NOT NULL       -- Unix time
);

-- Test users (replace the card IDs with the UIDs of your test cards)
INSERT INTO users VALUES (1111, 'A1B2C3D4');
INSERT INTO users VALUES (2222, '11223344');
