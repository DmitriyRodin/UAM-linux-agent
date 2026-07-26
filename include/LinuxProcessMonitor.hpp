#pragma once

#include "IProcessMonitor.hpp"
#include <atomic>
#include <thread>
#include <memory>

struct process_monitor_bpf;
struct ring_buffer;

class LinuxProcessMonitor : public IProcessMonitor {
public:
    LinuxProcessMonitor();
    ~LinuxProcessMonitor() override;

    bool initialize() override;
    void set_event_callback(ProcessEventCallback callback) override;
    bool start() override;
    void stop() override;

private:
    static int handle_ringbuf_event(void *ctx, void *data, size_t data_sz);
    void stopLinuxProcessMonitor();

    process_monitor_bpf* skel_{nullptr};
    ring_buffer* ring_buf_{nullptr};

    ProcessEventCallback event_callback_;
    std::atomic<bool> is_running_{false};
    std::thread poll_thread_;
};
