#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sys/stat.h> // For mkdir

namespace ChatServer {

class FileCache {
public:
    FileCache() = default;

    bool Initialize(const std::string& cache_directory) {
        cache_dir_ = cache_directory;

        // Create cache directory if it doesn't exist
        // Note: mkdir is from sys/stat.h, works on POSIX.
        // For Windows, one would use _mkdir.
        mkdir(cache_dir_.c_str(), 0777);

        log_filepath_ = cache_dir_ + "/" + GetCurrentDateString() + ".log";
        std::cout << "Cache file for today is: " << log_filepath_ << std::endl;
        return true;
    }

    void Write(const std::string& message) {
        std::ofstream log_file(log_filepath_, std::ios_base::app);
        if (log_file.is_open()) {
            log_file << message << std::endl;
        } else {
            std::cerr << "Failed to open cache file for writing: " << log_filepath_ << std::endl;
        }
    }

    std::vector<std::string> Load() {
        std::vector<std::string> messages;
        std::ifstream log_file(log_filepath_);
        if (log_file.is_open()) {
            std::string line;
            while (std::getline(log_file, line)) {
                messages.push_back(line);
            }
            std::cout << "Loaded " << messages.size() << " messages from cache file." << std::endl;
        } else {
            std::cout << "No existing cache file found for today, starting fresh." << std::endl;
        }
        return messages;
    }

private:
    std::string GetCurrentDateString() {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d");
        return ss.str();
    }

    std::string cache_dir_;
    std::string log_filepath_;
};

} // namespace ChatServer
