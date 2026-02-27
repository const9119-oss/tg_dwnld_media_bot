#include <iostream>
#include <string>
#include <curl/curl.h>

static size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}


// int main()
// {
// //

//    CURL *curl;
//   CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
//   std::string readBuffer;

//   curl = curl_easy_init();
//   if(curl) {
//     curl_easy_setopt(curl, CURLOPT_URL, "https://api.telegram.org/bot8207273507:AAGR2sQ4yQyYlkbJdfBBvuIX60p3iMAn47g/getUpdates?offset=1&timeout=0");
//     curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
//     curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
//     result = curl_easy_perform(curl);
//     curl_easy_cleanup(curl);

//     std::cout << readBuffer << std::endl;
//   }

//     return 0;
// }








 
// static const char *urls[] = {
//   "http://api.telegram.org/file/bot8207273507:AAGR2sQ4yQyYlkbJdfBBvuIX60p3iMAn47g/videos/file_8.mp4",
//   "http://api.telegram.org/file/bot8207273507:AAGR2sQ4yQyYlkbJdfBBvuIX60p3iMAn47g/thumbnails/file_7.jpg"
// };
 


#include <stdio.h>
#include <curl/curl.h>
#include <iostream>
#include <ctime>
#include <unistd.h>
#include <chrono>
#include "GlobalDefs.hpp"
using namespace std::chrono;


#include "Application.hpp"
#include <thread>


int main(int argc, char* argv[])
{
    if(argc > 1)
    {
        unsigned char new_log_level = std::stoi(argv[1]);
        if(new_log_level >= LOG_LEVEL_ERROR && new_log_level <= LOG_LEVEL_TRACE)
        {
            log_level = new_log_level;
        }
    }

    Application app;
    app.initialize();

    std::thread appThread([&app]() {
        app.run();
        });

    while(true)
    {
        char cmd = std::cin.get();
        if(cmd == 'q')
        {
            app.stop();
            break;
        }
        if(cmd == 'l')
        {
            unsigned char new_log_level;
            std::cin >> new_log_level;
            if(new_log_level >= LOG_LEVEL_ERROR && new_log_level <= LOG_LEVEL_TRACE)
            {
                log_level = new_log_level;
            }
        }
    }


    appThread.join();


    return 0;
    
    // CURL *curl;
    // FILE *fp;
    // CURLcode res;
    // char url[FILENAME_MAX]  = "http://api.telegram.org/file/bot8207273507:AAGR2sQ4yQyYlkbJdfBBvuIX60p3iMAn47g/thumbnails/file_7.jpg";
    // char outfilename[FILENAME_MAX] = "/home/user/Documents/bots/file.jpg";
    // curl = curl_easy_init();                                                                                                                                                                                                                                                           
    // if (curl)
    // {   
    //     fp = fopen(outfilename,"wb");
    //     curl_easy_setopt(curl, CURLOPT_URL, url);
    //     curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1);
    //     curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, NULL);
    //     curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    //     res = curl_easy_perform(curl);
    //     curl_easy_cleanup(curl);
    //     fclose(fp);
    // }


    // auto time_ = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    // std::cout<< time_ <<std::endl;
    // sleep(2);
    // time_ = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    // std::cout<< time_ <<std::endl;




    // return 0;
}