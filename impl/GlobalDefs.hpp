#pragma once
#include <string>
#include <cstdio>

#define GLOBAL_BOT_TOKEN "8207273507:AAGR2sQ4yQyYlkbJdfBBvuIX60p3iMAn47g"
#define GLOBAL_UPDATE_TIMEOUT_MS 10000
#define DOWNLOAD_THREAD_TIMEOUT_S  20
#define ROOTFILE_PATH "/home/user/Documents/storage/"
#define APP_DATA_FILENAME "app_data.json"
#define MIN_TIME_STEP 2
#define MAX_PHOTO_SIZE 30000000 // 10 MB
#define MAX_VIDEOSIZE 250000000 // 50 MB
#define MAX_SESSION_INACTIVITY 300 // 5 minutes

extern unsigned char log_level;
extern unsigned int g_start_session_id;
extern std::string g_save_dir_path;
extern bool g_extended_read_mode;
extern void recalculate_save_dir_path();
extern void eod_routine();

// LOGGING
#define LOG_LEVEL_ERROR 1
#define LOG_LEVEL_INFO 2
#define LOG_LEVEL_DEBUG 3
#define LOG_LEVEL_TRACE 4

#define ERROR(fmt, ...) if(log_level >= LOG_LEVEL_ERROR) { printf(fmt, ##__VA_ARGS__); printf("\n"); }
#define INFO(fmt, ...) if(log_level >= LOG_LEVEL_INFO) { printf(fmt, ##__VA_ARGS__); printf("\n"); }
#define DEBUG(fmt, ...) if(log_level >= LOG_LEVEL_DEBUG) { printf(fmt, ##__VA_ARGS__); printf("\n"); }
#define TRACE(fmt, ...) if(log_level >= LOG_LEVEL_TRACE) { printf(fmt, ##__VA_ARGS__); printf("\n"); }
#define MARK if(log_level >= LOG_LEVEL_TRACE) { printf("MARK: %s:%d\n", __FILE__, __LINE__); }

