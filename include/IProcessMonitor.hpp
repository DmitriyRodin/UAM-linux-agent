#pragma once

#include <string>
#include <functional>
#include <cstdint>

struct ProcessEvent {
    std::uint32_t pid;
    std::string process_name;
};

using ProcessEventCallback = std::function<void(const ProcessEvent&)>;

class IProcessMonitor {
public:
    virtual ~IProcessMonitor() = default;

    virtual bool initialize() = 0;

    virtual void set_event_callback(ProcessEventCallback callback) = 0;

    virtual bool start() = 0;

    virtual void stop() = 0;
};
