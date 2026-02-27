#pragma once
#include "Communicator.hpp"
#include "Session.hpp"
#include <string>
#include <set>
#include <map>
#include <memory>
#include <thread>
#include <mutex>

class Processor {
public:
    static Processor& instance();

    Processor(const Processor&) = delete;
    Processor& operator=(const Processor&) = delete;
    Processor(Processor&&) = delete;
    Processor& operator=(Processor&&) = delete;

    void initialize();
    void shutdown();
    void process_updates();
    void process_sessions();

    void download_thrd_func();

private:
    enum class BlockingReason : int
    {
        BOT = 1,
        FLOODING = 2,
        LARGE_MEDIA_SIZE = 3
    };

    struct UserInfo
    {
        std::mutex mtx;
        std::list<std::shared_ptr<Session>> sessions;
        size_t daily_file_size{0};
        unsigned int last_message_timestamp{0};
    };

    Processor() = default;
    ~Processor();

    std::shared_ptr<Communicator> updatingCommunicator_;
    std::shared_ptr<Communicator> downloadingCommunicator_;

    std::string bot_token_;
    unsigned int last_update_id_{0};
    std::set<unsigned int> blocked_users_;
    std::map<unsigned int, std::pair<std::mutex, std::list<std::shared_ptr<Session>>>> sessions_;
    std::map<unsigned int, unsigned int> last_message_timestamp_;

    bool download_thread_stop_requested_{false};
    std::shared_ptr<std::thread> download_thread_;
};

