#include "Processor.hpp"
#include "GlobalDefs.hpp"
#include "Message.hpp"
#include <string>
#include <iostream>
#include <fstream>
#include <chrono>
#include <nlohmann/json.hpp>
using json = nlohmann::json;
using namespace std::chrono;

Processor& Processor::instance()
{
    static Processor instance;
    return instance;
}

Processor::~Processor() = default;

void Processor::initialize()
{
    updatingCommunicator_ = Communicator::getNewInstance();
    downloadingCommunicator_ = Communicator::getNewInstance();
    updatingCommunicator_->initialize(GLOBAL_BOT_TOKEN);
    downloadingCommunicator_->initialize(GLOBAL_BOT_TOKEN);

    download_thread_ = std::make_shared<std::thread>(&Processor::download_thrd_func, this);

    json config_json;
    std::string config_path = std::string(ROOTFILE_PATH) + APP_DATA_FILENAME;
    std::ifstream config_file(config_path);

    if (config_file.is_open())
    {
        config_file >> config_json;
    }
    if(config_json["current_session_id"] != nullptr)
    {
        g_start_session_id= config_json["current_session_id"];
    }
    else
    {
        g_start_session_id= 0;
    }
    INFO("Current Session ID: %u", g_start_session_id);
    if(config_json["blocked_users"] != nullptr)
    {
        for (const auto& user_id : config_json["blocked_users"])
        {
            blocked_users_.insert(static_cast<unsigned int>(user_id));
        }
    }
    if(config_json["unsaved_sessions"] != nullptr)
    {
        for (const auto& session_json : config_json["unsaved_sessions"])
        {
            unsigned int user_id = session_json["user_id"];
            unsigned int timestamp = session_json["timestamp"];
            std::shared_ptr<Session> session = std::make_shared<Session>(user_id, timestamp, downloadingCommunicator_);
            for (const auto& text_line : session_json["text_lines"])
            {
                session->add_text_line(text_line);
            }
            for (const auto& photo_line : session_json["photo_lines"])
            {
                session->add_photo_line(photo_line["file_id"], photo_line["file_size"]);
            }
            for (const auto& video_line : session_json["video_lines"])
            {
                session->add_video_line(video_line["file_id"], video_line["file_size"]);
            }
            sessions_[user_id].second.push_back(session);
        }
    }
}

void Processor::shutdown()
{
    download_thread_stop_requested_ = true;
    if (download_thread_ && download_thread_->joinable())
    {
        download_thread_->join();
    }

    json config_json;
    config_json["current_session_id"] = g_start_session_id;
    INFO("Saving current Session ID: %u", g_start_session_id);
    config_json["blocked_users"] = std::vector<unsigned int>(blocked_users_.begin(), blocked_users_.end());
    INFO("Saving %zu blocked users.", blocked_users_.size());
    std::vector<json> unsaved_sessions_json;
    for (const auto& user_sessions_pair : sessions_)
    {
        for (const auto& session : user_sessions_pair.second.second)
        {
            if(!session->all_media_downloaded() || session->get_state() != Session::CLOSED)
            {
                json session_json;
                session_json["user_id"] = user_sessions_pair.first;
                session_json["timestamp"] = session->get_timestamp();
                session_json["text_lines"] = session->get_text_lines();
                std::vector<json> photo_lines_json;
                for (const auto& photo_line : session->get_photo_lines())
                {
                    if(photo_line.second.second == Session::SAVED)
                    {
                        continue; // Skip already saved media
                    }
                    json photo_line_json;
                    photo_line_json["file_id"] = photo_line.first;
                    photo_line_json["file_size"] = photo_line.second.first;
                    photo_lines_json.push_back(photo_line_json);
                }
                session_json["photo_lines"] = photo_lines_json;
                std::vector<json> video_lines_json;
                for (const auto& video_line : session->get_video_lines())
                {
                    if(video_line.second.second == Session::SAVED)
                    {
                        continue; // Skip already saved media
                    }
                    json video_line_json;
                    video_line_json["file_id"] = video_line.first;
                    video_line_json["file_size"] = video_line.second.first;
                    video_lines_json.push_back(video_line_json);
                }
                session_json["video_lines"] = video_lines_json;
                unsaved_sessions_json.push_back(session_json);
            }
        }
    }
    config_json["unsaved_sessions"] = unsaved_sessions_json;

    std::string config_path = std::string(ROOTFILE_PATH) + APP_DATA_FILENAME;
    std::ofstream config_file(config_path);
    if (config_file.is_open())
    {
        config_file << config_json.dump(4);
    }
}

void Processor::process_updates()
{
    std::string buffer;
    updatingCommunicator_->get_updates(last_update_id_ + 1, buffer);
    size_t position = 0;
    unsigned int update_id = 0;

    do
    {
        position = buffer.find("\"update_id\":", position);
        DEBUG("===========================");
        if (position != std::string::npos)
        {
            position += 12; // Move past "\"update_id\":"
            unsigned int update_id = std::stoi(buffer.substr(position));
            DEBUG("Found update ID: %u", update_id);
            if (update_id > last_update_id_)
            {
                last_update_id_ = update_id;
                DEBUG("Received update with ID: %u", update_id);
            }
            else
            {
                DEBUG("Skip already processed update with ID: %u", update_id);
                continue; // Skip already processed update
            }
        }
        else
        {
            DEBUG("No more updates found.");
            return; // No more updates found
        }

        // Extract message from JSON
        std::string message_json;
        position = buffer.find("\"message\":", position);
        if(position == std::string::npos)
        {
            ERROR("No message found in update ID: %u", update_id);
            continue; // No message found in this update
        }
        position += 10; // Move past "\"message\":"
            
        // Find the opening brace of the message object
        size_t message_start = buffer.find("{", position);
        if (message_start != std::string::npos)
        {
            // Find the matching closing brace
            int brace_count = 1;
            size_t message_end = message_start + 1;
            
            while (brace_count > 0 && message_end < buffer.length())
            {
                if (buffer[message_end] == '{') brace_count++;
                else if (buffer[message_end] == '}') brace_count--;
                message_end++;
            }
            
            if (brace_count == 0)
            {
                message_json = buffer.substr(message_start, message_end - message_start);
                INFO("Message JSON: %s", message_json.c_str());
            }
        }

        Message msg;
        msg.parseMainInfo(message_json);

        if(blocked_users_.find(msg.get_user_id()) != blocked_users_.end())
        {
            INFO("Blocked user %u sent a message. Ignoring.", msg.get_user_id());
            continue; // Skip messages from blocked users
        }
        if(msg.get_is_bot())
        {
            INFO("Message from bot %s ignored.", msg.get_username().c_str());
            INFO("Blocking user %u for future messages.", msg.get_user_id());
            blocked_users_.insert(msg.get_user_id());
            sessions_.erase(msg.get_user_id());
            last_message_timestamp_.erase(msg.get_user_id());
            continue; // Skip messages from bots
        }
        if(msg.get_timestamp() < last_message_timestamp_[msg.get_user_id()] + MIN_TIME_STEP)
        {
            INFO("Message from user %u ignored due to time step limit.", msg.get_user_id());
            INFO("Blocking user %u for future messages.", msg.get_user_id());
            blocked_users_.insert(msg.get_user_id());
            sessions_.erase(msg.get_user_id());
            last_message_timestamp_.erase(msg.get_user_id());
            continue; // Skip messages that are too close in time
        }

        bool new_session = false;
        std::shared_ptr<Session> session;
        if(sessions_.find(msg.get_user_id()) != sessions_.end())
        {
            // user id found, get last session for user and check its state
            std::lock_guard<std::mutex> lock(sessions_[msg.get_user_id()].first);
            if(sessions_[msg.get_user_id()].second.size() == 0 ||
                    sessions_[msg.get_user_id()].second.back()->get_state() == Session::CLOSED)
            {
                session = std::make_shared<Session>(msg.get_user_id(), msg.get_timestamp(), downloadingCommunicator_);
                sessions_[msg.get_user_id()].second.push_back(session);
            }
            else
            {
                session = sessions_[msg.get_user_id()].second.back();
            }
        }
        else
        {
            // user id not found, create new session for new user
            session = std::make_shared<Session>(msg.get_user_id(), msg.get_timestamp(), downloadingCommunicator_);
            sessions_[msg.get_user_id()].second.push_back(session);
        }
        last_message_timestamp_[msg.get_user_id()] = msg.get_timestamp();
        session->update_activity(msg.get_timestamp());

        if( sessions_.find(msg.get_user_id()) != sessions_.end() &&
             (sessions_[msg.get_user_id()]).second.size() > 1 &&
                (*(std::next( (sessions_.find(msg.get_user_id()))->second.second.rbegin(), 1)))->get_state() == Session::ACTIVE)
        {
            ERROR("Next session opened while previous not closed for user %u. Blocking user.", msg.get_user_id());
        }


        msg.parseAdditionalInfo(message_json);

        session->add_text_line(msg.get_text());
        if(!msg.get_photo_file().empty())
        {
            session->add_photo_line(msg.get_photo_file(), msg.get_photo_file_size());
        }
        if(!msg.get_video_file().empty())
        {
            if(msg.get_video_file_size() > MAX_VIDEOSIZE)
            {
                ERROR("Video file size %u exceeds maximum allowed size. Ignoring video.", msg.get_video_file_size());
            }
            else
            {
                session->add_video_line(msg.get_video_file(), msg.get_video_file_size());
            }
        }
    } while(update_id < last_update_id_);

    DEBUG("Finished processing updates. Last update ID: %u", last_update_id_);
}

void Processor::process_sessions()
{
    for (auto& user_sessions_pair : sessions_)
    {
        if(!user_sessions_pair.second.second.empty() && 
                user_sessions_pair.second.second.back()->get_state() == Session::ACTIVE && 
                user_sessions_pair.second.second.back()->get_last_activity() < duration_cast<seconds>(system_clock::now().time_since_epoch()).count() - MAX_SESSION_INACTIVITY)
        {
            DEBUG("Session for user %u timed out. Closing session.", user_sessions_pair.first);
            DEBUG("last activity: %d, current time: %ld", user_sessions_pair.second.second.back()->get_last_activity(), duration_cast<seconds>(system_clock::now().time_since_epoch()).count());
            user_sessions_pair.second.second.back()->close();
        }
        bool todo_delete = true;
        while(todo_delete)
        {
            if(!user_sessions_pair.second.second.empty() &&
                    user_sessions_pair.second.second.front()->all_media_downloaded() &&
                    user_sessions_pair.second.second.front()->get_state() == Session::CLOSED)
            {
                DEBUG("Session for user %u completed and closed. Deleting session.", user_sessions_pair.first);
                //// locked
                std::lock_guard<std::mutex> lock(user_sessions_pair.second.first);
                user_sessions_pair.second.second.pop_front();
                //// locked
            }
            else
            {
                todo_delete = false;
            }
        }
    }
}

void Processor::download_thrd_func()
{
    while(download_thread_stop_requested_ == false)
    {
        DEBUG("Download cycle for the sessions");
        const uint64_t current_time = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        for (auto& user_sessions_pair : sessions_)
        {
            user_sessions_pair.second.first.lock();
            std::list<std::shared_ptr<Session>>& sessions_list = user_sessions_pair.second.second;
            user_sessions_pair.second.first.unlock();
            for (auto& session : sessions_list)
            {
                if(session->get_state() == Session::CLOSED)
                {
                    session->download_finish();
                }
                session->download_media();
            }
        }
        const uint64_t end_time = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        DEBUG("Download cycle completed in %lu ms", end_time - current_time);
        if(end_time - current_time < DOWNLOAD_THREAD_TIMEOUT_S * 1000)
        {
            const uint64_t sleep_for_time = DOWNLOAD_THREAD_TIMEOUT_S * 1000 - (end_time - current_time);
            DEBUG("Sleeping for %lu ms before next download cycle", sleep_for_time);
            std::this_thread::sleep_for(std::chrono::milliseconds(sleep_for_time)); // Sleep to prevent busy waiting
        }
    }
}

