#include <iostream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

namespace ChatClient {

constexpr int PORT = 8080;
constexpr const char* SERVER_ADDRESS = "127.0.0.1";

class Client {
public:
    Client() : connect_fd(-1) {}

    bool InitializeAndConnect() {
        connect_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (connect_fd < 0) {
            std::cerr << "Failed to create socket" << std::endl;
            return false;
        }

        sockaddr_in server_addr;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(PORT);

        if (inet_pton(AF_INET, SERVER_ADDRESS, &server_addr.sin_addr) <= 0) {
            std::cerr << "Invalid address/ Address not supported" << std::endl;
            close(connect_fd);
            return false;
        }

        if (connect(connect_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            std::cerr << "Connection Failed" << std::endl;
            close(connect_fd);
            return false;
        }

        std::cout << "Connected to the server." << std::endl;
        return true;
    }

    // This is now a simple "fire and forget" send.
    // It reads one line from stdin, sends it, and exits.
    void SendAndExit() {
        std::string line;
        if (std::getline(std::cin, line)) {
            ssize_t bytes_sent = send(connect_fd, line.c_str(), line.length(), 0);
            if (bytes_sent < 0) {
                std::cerr << "Send failed" << std::endl;
            } else {
                std::cout << "Sent: " << line << std::endl;
            }
        }
    }

    void Shutdown() {
        if (connect_fd >= 0) {
            close(connect_fd);
        }
    }

private:
    int connect_fd;
};

} // namespace ChatClient

int main() {
    ChatClient::Client client;
    if (client.InitializeAndConnect()) {
        client.SendAndExit();
    }
    client.Shutdown();
    return 0;
}
