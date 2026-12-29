PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS categories (
    id   INTEGER PRIMARY KEY,
    name TEXT NOT NULL UNIQUE CHECK (trim(name) <> '')
);

CREATE TABLE IF NOT EXISTS expenses (
    id          INTEGER PRIMARY KEY,
    amount      INTEGER NOT NULL CHECK (amount > 0), -- копейки
    category_id INTEGER NOT NULL DEFAULT 1 REFERENCES categories(id) ON DELETE SET DEFAULT,
    description TEXT NOT NULL CHECK (trim(description) <> ''),
    created_at  TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
);

CREATE TABLE IF NOT EXISTS budget (
    id           INTEGER PRIMARY KEY CHECK (id = 1),
    limit_amount INTEGER NOT NULL CHECK (limit_amount > 0) -- копейки
);

CREATE INDEX IF NOT EXISTS idx_expenses_category_id ON expenses(category_id);

INSERT OR IGNORE INTO categories (id, name) VALUES (1, 'Без категории');