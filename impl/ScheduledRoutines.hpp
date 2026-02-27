#pragma once
#include <string>

class ScheduledRoutines {
public:
    static void schedule();
private:
    ScheduledRoutines();
    ~ScheduledRoutines();

    constexpr static unsigned int cleanup_sessions{5000};
    constexpr static unsigned int backup_to_disc{60000};

    unsigned int interval{60};
};