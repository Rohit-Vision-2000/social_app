#pragma once

#include <string>
#include <iostream>
#include <vector>

// -- MOCK IMPLEMENTATION --
// This is a mock implementation because the librdkafka-dev package is not available.

namespace Chat {

class KafkaConsumer {
public:
    KafkaConsumer() = default;
    ~KafkaConsumer() = default;

    bool Initialize(const std::string& brokers, const std::string& topic_name, const std::string& group_id) {
        std::cout << "[KAFKA CONSUMER MOCK] Initializing consumer for brokers '" << brokers
                  << "', topic '" << topic_name << "', group '" << group_id << "'" << std::endl;
        // Pre-populate with some mock messages for testing.
        mock_messages.push_back(R"({"type": "signup", "payload": {"username": "jules", "password_hash": "abc"}})");
        mock_messages.push_back(R"({"type": "message", "payload": {"user_id": 1, "text": "Hello from Jules!"}})");
        return true;
    }

    // Returns one message at a time, or an empty string if no messages are available.
    std::string Consume() {
        if (mock_messages.empty()) {
            // In a real consumer, this would block waiting for messages.
            // Here, we just indicate no more messages.
            return "";
        }
        std::string msg = mock_messages.front();
        mock_messages.erase(mock_messages.begin());
        std::cout << "[KAFKA CONSUMER MOCK] Consumed message: " << msg << std::endl;
        return msg;
    }

private:
    std::vector<std::string> mock_messages;
};

} // namespace Chat
