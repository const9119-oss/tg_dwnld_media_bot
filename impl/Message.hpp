#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include <string>

class Message {
public:
    Message();
    ~Message();

    // Functional part
    void parseMainInfo(const std::string& message_json);
    void parseAdditionalInfo(const std::string& message_json);

    // Getters
    unsigned int get_user_id() const { return user_id_; }
    bool get_is_bot() const { return is_bot_; }
    std::string get_username() const { return username_; }
    unsigned int get_timestamp() const { return timestamp_; }
    const std::string& get_text() const { return text_; }
    const std::string& get_photo_file() const { return photo_file_id_; }
    const unsigned int get_photo_file_size() const { return photo_file_size_; }
    const std::string& get_video_file() const { return video_file_id_; }
    const unsigned int get_video_file_size() const { return video_file_size_; }
private:
    void parse_photo_info(const std::string& message_json);
    void parse_video_info(const std::string& message_json);
// main info
    unsigned int user_id_;
    bool is_bot_;
    std::string username_;
    unsigned int timestamp_;
// additional info
    std::string text_;
    std::string photo_file_id_;
    unsigned int photo_file_size_{0};
    std::string video_file_id_;
    unsigned int video_file_size_{0};
};

#endif // MESSAGE_HPP
