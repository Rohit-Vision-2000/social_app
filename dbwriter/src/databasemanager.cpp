#include "databasemanager.hpp"
#include <iostream>

// -- MOCK IMPLEMENTATION --
// This is a mock implementation because the sqlite3 library is not yet
// integrated into the build.

namespace Chat {

DatabaseManager::DatabaseManager() : db_handle(nullptr) {}
DatabaseManager::~DatabaseManager() {}

bool DatabaseManager::Initialize(const std::string& db_path) {
    std::cout << "[DB MOCK] Initializing database at path: " << db_path << std::endl;
    // We would normally call sqlite3_open here.
    return true;
}

bool DatabaseManager::CreateUser(const std::string& username, const std::string& password_hash) {
    std::cout << "[DB MOCK] Creating user '" << username << "' with password hash '" << password_hash << "'" << std::endl;
    // We would normally execute an INSERT statement here.
    return true;
}

int64_t DatabaseManager::ValidateUser(const std::string& username, const std::string& password_hash) {
    std::cout << "[DB MOCK] Validating user '" << username << "' with password hash '" << password_hash << "'" << std::endl;
    // We would normally execute a SELECT statement here.
    // Returning 1 to simulate a successful login for user with ID 1.
    if (username == "test" && password_hash == "pass") {
        return 1;
    }
    return 0;
}

bool DatabaseManager::SaveMessage(int64_t user_id, const std::string& message_text) {
    std::cout << "[DB MOCK] Saving message from user " << user_id << ": " << message_text << std::endl;
    // We would normally execute an INSERT statement here.
    return true;
}

std::vector<Message> DatabaseManager::GetMessagesSince(int64_t timestamp) {
    std::cout << "[DB MOCK] Getting messages since timestamp " << timestamp << std::endl;
    // We would normally execute a SELECT statement here.
    // Return an empty vector for now.
    return {};
}

} // namespace Chat
