#ifndef SESSION_HPP
#define SESSION_HPP

#include <string>
#include <list>
#include <utility>
#include <memory>
#include <ctime>
#include <filesystem>
#include "GlobalDefs.hpp"
#include "Communicator.hpp"

class Session {
public:
enum State {
    ACTIVE,
    CLOSED
};

enum MediaState {
    UNSAVED,
    DOWNLOADING,
    SAVED
};
    Session();
    Session(unsigned int user_id, unsigned int timestamp, std::shared_ptr<Communicator> communicator);
    ~Session();

    // Functional part
    bool all_media_downloaded();
    void download_media();
    void download_finish();
    inline void close() { state_ = CLOSED; }

    // Modifiers
    inline void add_text_line(const std::string& line) {text_lines_.push_back(line);}
    inline void add_photo_line(const std::string& line, unsigned int file_size) 
    {
        photo_lines_.emplace_back(line, std::make_pair(file_size, UNSAVED));
    }
    inline void add_video_line(const std::string& line, unsigned int file_size)
    {
        video_lines_.emplace_back(line, std::make_pair(file_size, UNSAVED));
    }
    inline void update_activity(unsigned int last_activity) { last_activity_ = last_activity; }

    // Getters
    inline unsigned int get_last_activity() const { return last_activity_; }
    inline unsigned int get_timestamp() const { return timestamp_; }
    inline State get_state() const { return state_; }

    inline const std::list<std::string>& get_text_lines() const { return text_lines_; }
    inline const std::list<std::pair<std::string, std::pair<unsigned int, MediaState>>>& get_photo_lines() const { return photo_lines_; }
    inline const std::list<std::pair<std::string, std::pair<unsigned int, MediaState>>>& get_video_lines() const { return video_lines_; }

private:
    std::shared_ptr<Communicator> communicator_;
    State state_;
    bool dir_created_{false};
    std::string save_dir_path_;
    unsigned int session_id_;
    unsigned int user_id_;
    unsigned int timestamp_;
    unsigned int last_activity_;
    std::list<std::string> text_lines_;
    std::list<std::pair<std::string, std::pair<unsigned int, MediaState>>> photo_lines_;
    std::list<std::pair<std::string, std::pair<unsigned int, MediaState>>> video_lines_;

    void open_dir();
    void download_photo(std::pair<std::string, std::pair<unsigned int, MediaState>>& photo_entry);
    void download_video(std::pair<std::string, std::pair<unsigned int, MediaState>>& video_entry);
};

#endif // SESSION_HPP
