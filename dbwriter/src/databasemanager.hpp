#pragma once

#include <string>
#include <vector>
#include <cstdint>

// Forward declare SQLite types to avoid including the header yet
struct sqlite3;

namespace Chat {

// A struct to hold message data retrieved from the database
struct Message {
    int64_t id;
    int64_t user_id;
    std::string text;
    int64_t timestamp;
};

class DatabaseManager {
public:
    DatabaseManager();
    ~DatabaseManager();

    // Opens the database file and creates tables if they don't exist.
    bool Initialize(const std::string& db_path);

    // Creates a new user. Returns true on success.
    bool CreateUser(const std::string& username, const std::string& password_hash);

    // Validates user credentials. Returns user ID on success, 0 on failure.
    int64_t ValidateUser(const std::string& username, const std::string& password_hash);

    // Saves a chat message to the database.
    bool SaveMessage(int64_t user_id, const std::string& message_text);

    // Retrieves all messages since a given timestamp.
    std::vector<Message> GetMessagesSince(int64_t timestamp);

private:
    sqlite3* db_handle;
};

} // namespace Chat
