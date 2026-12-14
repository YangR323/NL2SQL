CREATE TABLE IF NOT EXISTS datasource (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    file_path TEXT NOT NULL UNIQUE,
    last_opened_at DATETIME
);

CREATE TABLE IF NOT EXISTS query_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    datasource_id INTEGER NOT NULL,
    natural_language TEXT NOT NULL,
    prompt_sent TEXT,
    ai_raw_response TEXT,
    generated_sql TEXT NOT NULL,
    execution_time_ms INTEGER,
    returned_rows INTEGER,
    is_success BOOLEAN,
    error_message TEXT,
    is_degraded BOOLEAN DEFAULT 0,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(datasource_id) REFERENCES datasource(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_history_time ON query_history(datasource_id, created_at DESC);

CREATE TABLE IF NOT EXISTS favorite (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    history_id INTEGER UNIQUE NOT NULL,
    alias TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(history_id) REFERENCES query_history(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS schema_cache (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    datasource_id INTEGER NOT NULL,
    table_name TEXT NOT NULL,
    column_info_json TEXT NOT NULL,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(datasource_id) REFERENCES datasource(id) ON DELETE CASCADE
);