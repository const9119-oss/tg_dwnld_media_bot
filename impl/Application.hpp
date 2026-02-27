#pragma once
#include "Processor.hpp"
#include <cstdint>

class Application {
public:
    Application();
    ~Application();

    void initialize();
    void run();
    void stop() { stop_requested_ = true; }

private:
    bool stop_requested_{false};
    uint64_t last_update_time_{0};
};