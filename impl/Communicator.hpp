#pragma once
#include <string>
#include <memory>
#include <curl/curl.h>

class Communicator
{
public:
    Communicator() = default;
    ~Communicator();
    static std::shared_ptr<Communicator> getNewInstance();

    Communicator(const Communicator&) = delete;
    Communicator& operator=(const Communicator&) = delete;
    Communicator(Communicator&&) = delete;
    Communicator& operator=(Communicator&&) = delete;

    void initialize(const std::string& bot_token);
    void get_updates(unsigned long offset, std::string& buffer);
    void get_file(const std::string& file_id, std::string& buffer);
    void download_file(const std::string& file_path, const std::string& save_path);
private:
    std::string bot_token_;
    CURL* curl_{nullptr};
};
