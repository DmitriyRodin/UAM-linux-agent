#include <csignal>
#include <iostream>
#include <memory>

#include "IProcessMonitor.hpp"
#include "LinuxProcessMonitor.hpp"

std::atomic<bool> g_stop_requested{false};

void signal_handler(int) {
  g_stop_requested = true;
}

int main() {
  std::signal(SIGINT, signal_handler);
  std::signal(SIGTERM, signal_handler);

  std::unique_ptr<IProcessMonitor> monitor =
      std::make_unique<LinuxProcessMonitor>();

  monitor->set_event_callback([](const ProcessEvent& event) {
    std::cout << "[UAM Agent] New process PID: " << event.pid
              << ", process name:" << event.process_name << std::endl;
  });

  if (!monitor->initialize()) {
    std::cerr << "Initialization failed" << std::endl;
    return EXIT_FAILURE;
  }

  std::cout << "UAM monitoring started" << std::endl;
  monitor->start();

  while (!g_stop_requested) {
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }

  std::cout << std::endl << "Stopping UAM agent" << std::endl;
  monitor->stop();

  return EXIT_SUCCESS;
}
