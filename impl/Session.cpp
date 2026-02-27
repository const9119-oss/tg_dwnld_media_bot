#include "Session.hpp"
#include "GlobalDefs.hpp"
#include <fstream>

Session::Session() : session_id_(0), user_id_(0), last_activity_(0)
{
}

Session::Session(unsigned int user_id, unsigned int timestamp, std::shared_ptr<Communicator> communicator) 
    :   session_id_(g_start_session_id++),
        user_id_(user_id),
        timestamp_(timestamp),
        last_activity_(timestamp),
        state_(ACTIVE),
        communicator_(communicator)
{
    save_dir_path_ = g_save_dir_path + std::to_string(session_id_) + "/";
}

Session::~Session() = default;

bool Session::all_media_downloaded()
{
    for(const auto& photo_line : photo_lines_)
    {
        if(photo_line.second.second != SAVED)
        {
            return false;
        }
    }
    for(const auto& video_line : video_lines_)
    {
        if(video_line.second.second != SAVED)
        {
            return false;
        }
    }
    return true;
}

void Session::download_media()
{
    open_dir();
    for(auto& photo_line : photo_lines_)
    {
        download_photo(photo_line);
    }
    for(auto& video_line : video_lines_)
    {
        download_video(video_line);
    }
}

void Session::download_finish()
{
    open_dir();
    std::ofstream output_file(save_dir_path_ + "txt.txt");
    if (output_file.is_open())
    {
        for (const auto& text_line : text_lines_)
        {
            output_file << text_line << "\n";
        }
        output_file.close();
    }
}

void Session::open_dir()
{
    if (!std::filesystem::exists(save_dir_path_))
    {
        DEBUG("Creating directory for session: %s", save_dir_path_.c_str());
        std::filesystem::create_directories(save_dir_path_);
        dir_created_ = true;
    }
    else if (!dir_created_)
    {
        DEBUG("Directory already exists for session but dir_created_ flag is false. Marking dir_created_ as true. Directory: %s", save_dir_path_.c_str());
        dir_created_ = true;
    }
}

void Session::download_photo(std::pair<std::string, std::pair<unsigned int, MediaState>>& photo_entry)
{
    if(photo_entry.second.second != UNSAVED)
    {
        return;
    }
    std::string buffer;
    photo_entry.second.second = DOWNLOADING;
    communicator_->get_file(photo_entry.first, buffer);
    DEBUG("photo_file_buffer: %s", buffer.c_str());
    // check file_id
    size_t pos = buffer.find("file_id\":\"");
    if (pos == std::string::npos)
    {
        ERROR("file_id not found in getFile response for photo.");
        return;
    }
    size_t start = pos + 10; // length of "file_id\":\""
    size_t end = buffer.find("\"", start);
    if(end == std::string::npos)    
    {
        ERROR("Closing quote for file_id not found in getFile response for photo.");
        return;
    }
    std::string file_id = buffer.substr(start, end - start);
    if(file_id != photo_entry.first)
    {
        ERROR("Extracted file_id does not match expected file_id for photo. Extracted: %s, Expected: %s", file_id.c_str(), photo_entry.first.c_str());
        return;
    }
    // check file size
    pos = buffer.find("file_size\":", pos);
    if (pos == std::string::npos)
    {
        ERROR("size not found in getFile response for photo.");
        return;
    }
    pos += 11; // length of "file_size\":"
    end = buffer.find(",", pos);
    if(end == std::string::npos)
    {

        ERROR("Comma after file size not found in getFile response for photo.");
        return;
    }
    unsigned int file_size = std::stoi(buffer.substr(pos, end - pos));
    if(file_size != photo_entry.second.first)
    {
        ERROR("Extracted file_size does not match expected file_size for photo. Extracted: %u, Expected: %u", file_size, photo_entry.second.first);
        return;
    }
    // get file_path
    pos = buffer.find("file_path\":\"", pos);
    if (pos == std::string::npos)
    {
        ERROR("file_path not found in getFile response for photo.");
        return;
    }
    start = pos + 12; // length of "file_path\":\""
    end = buffer.find("\"", start);
    if(end == std::string::npos)
    {
        ERROR("Closing quote for file_path not found in getFile response for photo.");
        return;
    }
    std::string file_path = buffer.substr(start, end - start);
    DEBUG("Extracted file_path: %s", file_path.c_str());
    // extract file extension
    size_t ext_pos = file_path.find_last_of(".");
    if(ext_pos == std::string::npos)
    {
        ERROR("File extension not found in file_path: %s", file_path.c_str());
        return;
    }
    std::string file_extension = file_path.substr(ext_pos); 
    // download file
    communicator_->download_file(file_path, save_dir_path_ + file_id + file_extension);
    photo_entry.second.second = SAVED;
    DEBUG("Downloaded photo %s", photo_entry.first.c_str());
}

void Session::download_video(std::pair<std::string, std::pair<unsigned int, MediaState>>& video_entry)
{
    if(video_entry.second.second != UNSAVED)
    {
        return;
    }

    std::string buffer;
    video_entry.second.second = DOWNLOADING;
    DEBUG("Starting download for video: %s", video_entry.first.c_str());
    communicator_->get_file(video_entry.first, buffer);
    DEBUG("video_file_buffer: %s", buffer.c_str());
    // check file_id
    size_t pos = buffer.find("file_id\":\"");
    if (pos == std::string::npos)
    {
        ERROR("file_id not found in getFile response for video.");
        return;
    }
    size_t start = pos + 10; // length of "file_id\":\""
    size_t end = buffer.find("\"", start);
    if(end == std::string::npos)
    {
        ERROR("Closing quote for file_id not found in getFile response for video.");
        return;
    }
    std::string file_id = buffer.substr(start, end - start);
    DEBUG("Found video file_id: %s", file_id.c_str());
    if(file_id != video_entry.first)
    {
        ERROR("Extracted file_id does not match expected file_id for video. Extracted: %s, Expected: %s", file_id.c_str(), video_entry.first.c_str());
        return;
    }
    // check file size
    pos = buffer.find("file_size\":", pos);
    if (pos == std::string::npos)
    {
        ERROR("size not found in getFile response for video.");
        return;
    }
    pos += 11; // length of "file_size\":"
    end = buffer.find(",", pos);
    if(end == std::string::npos)
    {   
        ERROR("Comma after file size not found in getFile response for video.");
        return;
    }
    unsigned int file_size = std::stoi(buffer.substr(pos, end - pos));
    if(file_size != video_entry.second.first)
    {   
        ERROR("Extracted file_size does not match expected file_size for video. Extracted: %u, Expected: %u", file_size, video_entry.second.first);
        return;
    }
    // get file_path
    pos = buffer.find("file_path\":\"", pos);
    if (pos == std::string::npos)
    {   
        ERROR("file_path not found in getFile response for video.");
        return;
    }
    start = pos + 12; // length of "file_path\":\""
    end = buffer.find("\"", start);
    if(end == std::string::npos)
    {   
        ERROR("Closing quote for file_path not found in getFile response for video.");
        return;
    }
    std::string file_path = buffer.substr(start, end - start);
    DEBUG("Extracted file_path: %s", file_path.c_str());
    // extract file extension
    size_t ext_pos = file_path.find_last_of(".");
    if(ext_pos == std::string::npos)
    {   
        ERROR("File extension not found in file_path: %s", file_path.c_str());
        return;
    }
    std::string file_extension = file_path.substr(ext_pos); 
    // download file

    communicator_->download_file(file_path, save_dir_path_ + file_id + file_extension);
    
    video_entry.second.second = SAVED;
    DEBUG("Downloaded video: %s", video_entry.first.c_str());
}