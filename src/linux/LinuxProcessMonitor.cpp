#include "LinuxProcessMonitor.hpp"

#include <bpf/libbpf.h>

#include <iostream>

#include "process_monitor.skel.h"

struct bpf_event_t {
  unsigned int pid;
  char comm[16];
};

LinuxProcessMonitor::LinuxProcessMonitor() = default;

LinuxProcessMonitor::~LinuxProcessMonitor() {
  stopLinuxProcessMonitor();
}

bool LinuxProcessMonitor::initialize() {
  skel_ = process_monitor_bpf::open();
  if (!skel_) {
    std::cerr << "[LinuxProcessMonitor]: Failed to open BPF skeleton"
              << std::endl;
    return false;
  }

  if (process_monitor_bpf::load(skel_)) {
    std::cerr << "[LinuxProcessMonitor]: Failed to load BPF skeleton"
              << std::endl;
    process_monitor_bpf::destroy(skel_);
    skel_ = nullptr;
    return false;
  }

  if (process_monitor_bpf::attach(skel_)) {
    std::cerr << "[LinuxProcessMonitor]: Failed to attach BPF skeleton"
              << std::endl;
    process_monitor_bpf::destroy(skel_);
    skel_ = nullptr;
    return false;
  }

  ring_buf_ = ring_buffer__new(bpf_map__fd(skel_->maps.events),
                               LinuxProcessMonitor::handle_ringbuf_event, this,
                               nullptr);

  if (!ring_buf_) {
    std::cerr << "[LinuxProcessMonitor]: Failed to create ring buffer"
              << std::endl;
    process_monitor_bpf::destroy(skel_);
    skel_ = nullptr;
    return false;
  }

  return true;
}

void LinuxProcessMonitor::set_event_callback(ProcessEventCallback callback) {
  event_callback_ = std::move(callback);
}

bool LinuxProcessMonitor::start() {
  if (!skel_ || !ring_buf_) {
    std::cerr << "[LinuxProcessMonitor]: Not initialized!" << std::endl;
    return false;
  }

  if (is_running_) return true;

  is_running_ = true;

  poll_thread_ = std::thread([this]() {
    while (is_running_) {
      int err = ring_buffer__poll(ring_buf_, 100);
      if (err < 0 && err != -EINTR) {
        std::cerr << "[LinuxProcessMonitor]: Error polling ring buffer: " << err
                  << std::endl;
        break;
      }
    }
  });

  return true;
}

void LinuxProcessMonitor::stop() {
  stopLinuxProcessMonitor();
}

void LinuxProcessMonitor::stopLinuxProcessMonitor() {
  if (!is_running_) {
    return;
  }

  is_running_ = false;

  if (poll_thread_.joinable()) {
    poll_thread_.join();
  }

  if (ring_buf_) {
    ring_buffer__free(ring_buf_);
    ring_buf_ = nullptr;
  }

  if (skel_) {
    process_monitor_bpf::destroy(skel_);
    skel_ = nullptr;
  }
}

int LinuxProcessMonitor::handle_ringbuf_event(void* ctx, void* data,
                                              size_t data_sz) {
  auto* self = static_cast<LinuxProcessMonitor*>(ctx);
  if (!self || !data) {
    return 0;
  }

  auto* raw_event = static_cast<const bpf_event_t*>(data);

  ProcessEvent event;
  event.pid = raw_event->pid;
  event.process_name = std::string(raw_event->comm);

  if (self->event_callback_) {
    self->event_callback_(event);
  }

  return 0;
}
