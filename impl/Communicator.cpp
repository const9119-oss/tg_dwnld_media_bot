#include "Communicator.hpp"
#include "GlobalDefs.hpp"
#include <iostream>
#include <fstream>
#include <cstring>
#include <curl/curl.h>

static size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::shared_ptr<Communicator> Communicator::getNewInstance()
{
    return std::make_shared<Communicator>();
}

Communicator::~Communicator()
{
    if (curl_)
    {
        curl_easy_cleanup(curl_);
        curl_ = nullptr;
    }
}

void Communicator::initialize(const std::string& bot_token)
{
    bot_token_ = bot_token;
    curl_ = curl_easy_init();

}

void Communicator::get_updates(unsigned long offset, std::string& buffer)
{
    if(!curl_)
    {
        ERROR("CURL not initialized!");
        return;
    }

    std::string url = "https://api.telegram.org/bot" + bot_token_ + "/getUpdates" + "?offset=" + std::to_string(offset) + "&timeout=0";
    DEBUG("URL for getting updates: %s", url.c_str());

    curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buffer);
    curl_easy_perform(curl_);
}

void Communicator::get_file(const std::string& file_id, std::string& buffer)
{
    if(!curl_)
    {
        ERROR("CURL not initialized!");
        return;
    }

    std::string url = "https://api.telegram.org/bot" + bot_token_ + "/getFile?file_id=" + file_id;
    DEBUG("URL for getting file: %s", url.c_str());

    curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buffer);
    curl_easy_perform(curl_);
    DEBUG("Response for get_file: %s", buffer.c_str());
}

void Communicator::download_file(const std::string& file_path, const std::string& save_path)
{
    if(!curl_)
    {
        ERROR("CURL not initialized!");
        return;
    }

    std::string url = "http://api.telegram.org/file/bot" + bot_token_ + "/" + file_path;
    DEBUG("URL for getting file: %s", url.c_str());
    char outfilename[FILENAME_MAX];
    FILE *fp;
    CURLcode res;
    memset(outfilename, 0, FILENAME_MAX);
    strncpy(outfilename, save_path.c_str(), FILENAME_MAX);                                                                                                                                                                                                                                                       
    if (curl_)
    {   
        fp = fopen(outfilename,"wb");
        curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 1);
        curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, NULL);
        curl_easy_setopt(curl_, CURLOPT_WRITEDATA, fp);
        res = curl_easy_perform(curl_);
        curl_easy_cleanup(curl_);
        fclose(fp);
    }
}
