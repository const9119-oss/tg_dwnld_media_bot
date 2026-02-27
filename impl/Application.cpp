#include "Application.hpp"
#include "Communicator.hpp"
#include "GlobalDefs.hpp"
#include <chrono>
#include <ctime>
#include <thread>
#include <iostream> 
using namespace std::chrono;

Application::Application() = default;

Application::~Application() = default;

void Application::initialize()
{
    last_update_time_ = 0;
    recalculate_save_dir_path();
    Processor::instance().initialize();
}

void Application::run()
{
    uint64_t daily_routines_next_run_time = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    while (!stop_requested_)
    {
        const uint64_t current_time = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        if(current_time < last_update_time_ + GLOBAL_UPDATE_TIMEOUT_MS)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(GLOBAL_UPDATE_TIMEOUT_MS - (current_time - last_update_time_)));
        }
        last_update_time_ = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();

        if(last_update_time_ >= daily_routines_next_run_time) // 24 hours in milliseconds
        {
            eod_routine();
            daily_routines_next_run_time = last_update_time_ + (86400000 - (last_update_time_ % 86400000));
        }

        Processor::instance().process_sessions();
        Processor::instance().process_updates();
    }
    Processor::instance().shutdown();
}