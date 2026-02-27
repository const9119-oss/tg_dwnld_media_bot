#include "Message.hpp"
#include "GlobalDefs.hpp"
#include <iostream>

Message::Message() : user_id_(0), is_bot_(false), timestamp_(0)
{
}

Message::~Message()
{

}

void Message::parseMainInfo(const std::string& message_json)
{
    // Process the message_json here
    int message_pos = 0;

    // mandatory fields
    message_pos = message_json.find("\"id\":");
    if (message_pos != std::string::npos)
    {
        message_pos += 5; // Move past "\"id\":"
        user_id_ = std::stoi(message_json.substr(message_pos));
        DEBUG("User ID: %u", user_id_);
    }
    message_pos = message_json.find("\"is_bot\":", message_pos);
    if (message_pos != std::string::npos)
    {
        message_pos += 9; // Move past "\"is_bot\":"
        size_t comma_pos = message_json.find(",", message_pos);
        if (comma_pos != std::string::npos)
        {
            std::string is_bot_value = message_json.substr(message_pos, comma_pos - message_pos);
            if (is_bot_value == "true")
            {
                is_bot_ = true;
            }
        }
    }

    message_pos = message_json.find("\"username\":", message_pos);
    if (message_pos != std::string::npos)
    {
        message_pos += 11; // Move past "\"username\":"
        size_t comma_pos = message_json.find(",", message_pos);
        if (comma_pos != std::string::npos)
        {
            username_ = message_json.substr(message_pos, comma_pos - message_pos);
            DEBUG("Username: %s", username_.c_str());
        }
    }
    
    message_pos = message_json.find("\"date\":", message_pos);
    if (message_pos != std::string::npos)
    {
        message_pos += 7; // Move past "\"date\":"
        size_t comma_pos = message_json.find(",", message_pos);
        if (comma_pos != std::string::npos)
        {
            timestamp_ = std::stoi(message_json.substr(message_pos, comma_pos - message_pos));
            DEBUG("Timestamp: %u", timestamp_);
        }
    }
}

void Message::parseAdditionalInfo(const std::string& message_json)
{
    int text_pos = message_json.find("\"text\":");
    if (text_pos != std::string::npos)
    {
        text_pos += 8; // Move past "\"text\":\""
        size_t text_end = message_json.find("\"", text_pos);
        if (text_end != std::string::npos)
        {
            text_ = message_json.substr(text_pos, text_end - text_pos);
            DEBUG("Text: %s", text_.c_str());
        }
    }
    // Process the message_json here for additional info like photo and video
    parse_photo_info(message_json);
    parse_video_info(message_json);
}

void Message::parse_photo_info(const std::string& message_json)
{
    int photo_pos = message_json.find("\"photo\":");
    if (photo_pos == std::string::npos)
    {
        return;
    }
    photo_pos += 8; // Move past "\"photo\":"
    while(photo_pos != std::string::npos)
    {
        photo_pos = message_json.find("file_id", photo_pos); // Move to the start of the first photo object
        if (photo_pos == std::string::npos)
        {
            break;
        }
        photo_pos += 10; // Move past "file_id\":\""
        std::string file_id = message_json.substr(photo_pos, message_json.find("\"", photo_pos) - photo_pos);
        DEBUG("Found photo file_id: %s", file_id.c_str());
        photo_pos = message_json.find("file_size", photo_pos);
        if (photo_pos == std::string::npos)
        {
            ERROR("No file_size found for photo.");
            break;
        }
        photo_pos += 11; // Move past "file_size\":"
        unsigned int file_size = std::stoi(message_json.substr(photo_pos, message_json.find(",", photo_pos) - photo_pos));
        DEBUG("Found photo file_size: %u", file_size);
        if(file_size > photo_file_size_ && file_size <= MAX_PHOTO_SIZE)
        {
            photo_file_id_ = file_id;
            photo_file_size_ = file_size;
        }
    }
    if(photo_file_id_.empty())
    {
        ERROR("No valid photo found in message.");
    }
    else
    {
        INFO("Selected photo file_id: %s with size: %u", photo_file_id_.c_str(), photo_file_size_);
    }
}
    
void Message::parse_video_info(const std::string& message_json)
{
    int video_pos = message_json.find("\"video\":");
    if (video_pos == std::string::npos)
    {
        DEBUG("No video found in message.");
        return;
    }
    video_pos += 9; // Move past "\"video\":\""
    int saved_pos = video_pos;
    video_pos = message_json.find("thumbnail", video_pos); // Move to the start of the video object
    if (video_pos == std::string::npos)
    {
        video_pos = saved_pos; // Reset to the start of the video object
        ERROR("No thumbnail found for video.");
    }
    else if(g_extended_read_mode)
    {
        video_pos += 12; // Move past "thumbnail\":\""
        saved_pos = video_pos;
        video_pos = message_json.find("file_id", video_pos); // Move to the start of the thumbnail object
        if (video_pos == std::string::npos)
        {
            video_pos = saved_pos; // Reset to the start of the thumbnail object
            ERROR("No file_id found for video thumbnail.");
        }
        else
        {
            video_pos += 10; // Move past "file_id\":\""    
            std::string video_thumbnail = message_json.substr(video_pos, message_json.find("\"", video_pos) - video_pos);
            DEBUG("Found video thumbnail: %s", video_thumbnail.c_str());
        }
    }
    saved_pos = video_pos;
    video_pos = message_json.find("thumb", video_pos);
    if(video_pos == std::string::npos)
    {
        video_pos = saved_pos; // Reset to the start of the video object
        ERROR("No thumb found for video.");
    }
    else if(g_extended_read_mode)
    {
        video_pos += 7; // Move past "thumb\":\""
        saved_pos = video_pos;
        video_pos = message_json.find("file_id", video_pos); // Move to the start of the thumb object
        if (video_pos == std::string::npos)
        {
            video_pos = saved_pos; // Reset to the start of the thumb object
            ERROR("No file_id found for video thumb.");
        }
        else
        {
            video_pos += 10; // Move past "file_id\":\""
            std::string video_thumb = message_json.substr(video_pos, message_json.find("\"", video_pos) - video_pos);
            DEBUG("Found video thumb: %s", video_thumb.c_str());
        }
    }
    video_pos = message_json.find("file_id", video_pos); // Move to the start of the video object
    if (video_pos == std::string::npos)
    {
        ERROR("No file_id found for video.");
        return;
    }
    video_pos += 10; // Move past "file_id\":\""
    video_file_id_ = message_json.substr(video_pos, message_json.find("\"", video_pos) - video_pos);
    DEBUG("Found video file_id: %s", video_file_id_.c_str());
    video_pos = message_json.find("file_size", video_pos);
    if (video_pos == std::string::npos)
    {
        ERROR("No file_size found for video.");
        return;
    }
    video_pos += 11; // Move past "file_size\":"
    video_file_size_ = std::stoi(message_json.substr(video_pos, message_json.find(",", video_pos) - video_pos));
    DEBUG("Found video file_size: %u", video_file_size_);
}


