#include "SqliteLogger.h"

#include <cstring>
#include <iostream>

const uint16_t BATCH_SIZE = 500;

SqliteLogger::SqliteLogger(std::string db_path, size_t queue_capacity)
    : db_path_(std::move(db_path)), queue_(queue_capacity) {}

SqliteLogger::~SqliteLogger() { stop(); }

bool SqliteLogger::initialize() {
  int rc = sqlite3_open(db_path_.c_str(), &db_);
  if (rc != SQLITE_OK) {
    std::cerr << "[SqliteLogger] Failed to open DB: " << sqlite3_errmsg(db_)
              << std::endl;
    return false;
  }

  sqlite3_exec(db_, "PRAGMA journal_mode = WAL;", nullptr, nullptr, nullptr);
  sqlite3_exec(db_, "PRAGMA synchronous = NORMAL;", nullptr, nullptr, nullptr);

  const char* create_table_sql = R"(
        CREATE TABLE IF NOT EXISTS process_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            pid INTEGER NOT NULL,
            process_name TEXT NOT NULL,
            timestamp DATETIME DEFAULT (datetime('now', 'localtime'))
        );
    )";

  char* err_msg = nullptr;
  rc = sqlite3_exec(db_, create_table_sql, nullptr, nullptr, &err_msg);
  if (rc != SQLITE_OK) {
    std::cerr << "[SqliteLogger] SQL error: " << err_msg << std::endl;
    sqlite3_free(err_msg);
    return false;
  }

  const char* insert_sql =
      "INSERT INTO process_logs (pid, process_name) VALUES (?, ?);";
  rc = sqlite3_prepare_v2(db_, insert_sql, -1, &insert_stmt_, nullptr);
  if (rc != SQLITE_OK) {
    std::cerr << "[SqliteLogger] Prepared stmt failed: " << sqlite3_errmsg(db_)
              << std::endl;
    return false;
  }

  is_running_ = true;
  worker_thread_ = std::thread(&SqliteLogger::worker_loop, this);

  std::cout << "[SqliteLogger] Async DB Worker started (WAL mode)" << std::endl;
  return true;
}

bool SqliteLogger::push_event(const ProcessEvent& event) {
  ProcessLogItem item{};
  item.pid = event.pid;

  std::strncpy(item.comm, event.process_name.c_str(), sizeof(item.comm) - 1);
  item.comm[sizeof(item.comm) - 1] = '\0';

  return queue_.push(item);
}

void SqliteLogger::worker_loop() {
  std::vector<ProcessLogItem> batch;
  batch.reserve(BATCH_SIZE);

  while (is_running_ || !queue_.empty()) {
    ProcessLogItem item;

    while (batch.size() < BATCH_SIZE && queue_.pop(item)) {
      batch.push_back(item);
    }

    if (!batch.empty()) {
      flush_batch(batch);
      batch.clear();
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
}

void SqliteLogger::flush_batch(const std::vector<ProcessLogItem>& batch) {
  sqlite3_exec(db_, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

  for (const auto& item : batch) {
    sqlite3_bind_int(insert_stmt_, 1, static_cast<int>(item.pid));
    sqlite3_bind_text(insert_stmt_, 2, item.comm, -1, SQLITE_STATIC);

    sqlite3_step(insert_stmt_);
    sqlite3_reset(insert_stmt_);
    sqlite3_clear_bindings(insert_stmt_);
  }

  sqlite3_exec(db_, "COMMIT;", nullptr, nullptr, nullptr);
}

void SqliteLogger::stop() {
  if (!is_running_) return;

  is_running_ = false;

  if (worker_thread_.joinable()) {
    worker_thread_.join();
  }

  if (insert_stmt_) {
    sqlite3_finalize(insert_stmt_);
    insert_stmt_ = nullptr;
  }

  if (db_) {
    sqlite3_close(db_);
    db_ = nullptr;
  }
}
