#include "GlobalDefs.hpp"
#include <filesystem>
#include <ctime>

unsigned char log_level = LOG_LEVEL_ERROR;
unsigned int g_start_session_id = 0;
std::string g_save_dir_path = "";
bool g_extended_read_mode = true;

void recalculate_save_dir_path()
{
    auto now = std::time(nullptr);
    auto tm = *std::localtime(&now);
    g_save_dir_path = std::string(ROOTFILE_PATH) + std::to_string(1900 + tm.tm_year) + "-" + 
                        std::to_string(1 + tm.tm_mon) + "-" + std::to_string(tm.tm_mday) + "/";
    if (!std::filesystem::exists(g_save_dir_path))
    {
        std::filesystem::create_directories(g_save_dir_path);
    }
}

void eod_routine()
{
    INFO("Executing end of day routine.");
    recalculate_save_dir_path();
    
}
