#pragma once

#include <sqlite3.h>

#include <atomic>
#include <boost/lockfree/spsc_queue.hpp>
#include <string>
#include <thread>
#include <vector>

#include "IProcessMonitor.h"
#include "BpfEvents.h"

const uint32_t MAX_QUEUE = 10000;

using ProcessLogItem = event_t;

class SqliteLogger {
 public:
  explicit SqliteLogger(std::string db_path, size_t queue_capacity = MAX_QUEUE);
  ~SqliteLogger();

  SqliteLogger(const SqliteLogger&) = delete;
  SqliteLogger& operator=(const SqliteLogger&) = delete;

  bool initialize();

  bool push_event(const ProcessEvent& event);

  void stop();

 private:
  void worker_loop();
  void flush_batch(const std::vector<ProcessLogItem>& batch);

  std::string db_path_;
  sqlite3* db_{nullptr};
  sqlite3_stmt* insert_stmt_{nullptr};

  boost::lockfree::spsc_queue<ProcessLogItem> queue_;

  std::thread worker_thread_;
  std::atomic<bool> is_running_{false};
};
