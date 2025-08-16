#include <iostream>
#include <vector>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <cstring>
#include <unordered_map>
#include <mutex>
#include <algorithm>

#include "file_cache.hpp"

namespace ChatServer {

// Configuration
constexpr int PORT = 8080;
constexpr int BUFFER_SIZE = 1024;
constexpr int MAX_EVENTS = 10000;
constexpr const char* CACHE_DIRECTORY = "cache";
constexpr const char* DB_FILE = "database.log";

struct ClientSession {
    int fd;
};

class Server {
public:
    Server() : listen_fd(-1), epoll_fd(-1) {}

    bool Initialize() {
        if (!file_cache.Initialize(CACHE_DIRECTORY)) {
            std::cerr << "Failed to initialize file cache." << std::endl;
            return false;
        }
        auto loaded_messages = file_cache.Load();
        std::cout << loaded_messages.size() << " historical messages loaded from cache." << std::endl;

        listen_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (listen_fd < 0) {
            std::cerr << "Failed to create listen socket" << std::endl;
            return false;
        }
        int opt = 1;
        setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        sockaddr_in server_addr;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_addr.s_addr = INADDR_ANY;
        server_addr.sin_port = htons(PORT);
        if (bind(listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            std::cerr << "Bind failed" << std::endl;
            close(listen_fd);
            return false;
        }
        if (listen(listen_fd, SOMAXCONN) < 0) {
            std::cerr << "Listen failed" << std::endl;
            close(listen_fd);
            return false;
        }
        epoll_fd = epoll_create1(0);
        if (epoll_fd < 0) {
            std::cerr << "epoll_create1 failed" << std::endl;
            close(listen_fd);
            return false;
        }
        AddEvent(listen_fd, EPOLLIN);
        std::cout << "Server initialized and listening on port " << PORT << std::endl;
        return true;
    }

    void Start() {
        int num_threads = std::thread::hardware_concurrency();
        for (int i = 0; i < num_threads; ++i) {
            worker_threads.emplace_back(&Server::WorkerThread, this);
        }
        std::cout << "Started " << num_threads << " worker threads." << std::endl;
        for (auto& thread : worker_threads) {
            thread.join();
        }
    }

    void Shutdown() {
        close(listen_fd);
        close(epoll_fd);
    }

private:
    void SetNonBlocking(int fd) {
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    }

    void AddEvent(int fd, uint32_t events) {
        epoll_event event;
        event.events = events;
        event.data.fd = fd;
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event) < 0) {
            std::cerr << "epoll_ctl ADD failed for fd " << fd << std::endl;
        }
    }

    void WorkerThread() {
        epoll_event events[MAX_EVENTS];
        while (true) {
            int n = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
            for (int i = 0; i < n; ++i) {
                if (events[i].data.fd == listen_fd) {
                    HandleNewConnection();
                } else {
                    HandleClientData(events[i].data.fd);
                }
            }
        }
    }

    void HandleNewConnection() {
        int client_fd = accept(listen_fd, nullptr, nullptr);
        if (client_fd < 0) {
            std::cerr << "accept failed" << std::endl;
            return;
        }
        SetNonBlocking(client_fd);
        AddEvent(client_fd, EPOLLIN | EPOLLET);
        {
            std::lock_guard<std::mutex> lock(sessions_mutex);
            sessions[client_fd] = {client_fd};
        }
        std::cout << "Client connected: " << client_fd << std::endl;
    }

    void DisconnectClient(int client_fd) {
        {
            std::lock_guard<std::mutex> lock(sessions_mutex);
            sessions.erase(client_fd);
        }
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, nullptr);
        close(client_fd);
        std::cout << "Client disconnected: " << client_fd << std::endl;
    }

    void HandleClientData(int client_fd) {
        char buffer[BUFFER_SIZE];
        ssize_t bytes_read = read(client_fd, buffer, BUFFER_SIZE);
        if (bytes_read > 0) {
            std::string message(buffer, bytes_read);

            // Write to daily cache file
            file_cache.Write(message);

            // Write to final database file directly, protected by a mutex
            {
                std::lock_guard<std::mutex> lock(db_file_mutex);
                std::ofstream db_file(DB_FILE, std::ios_base::app);
                if (db_file.is_open()) {
                    db_file << message << std::endl;
                }
            }

            // Broadcast to other clients
            BroadcastMessage(client_fd, message.c_str(), message.length());

        } else if (bytes_read == 0) {
            DisconnectClient(client_fd);
        } else {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                std::cerr << "Error reading from client: " << client_fd << " errno: " << errno << std::endl;
                DisconnectClient(client_fd);
            }
        }
    }

    void BroadcastMessage(int sender_fd, const char* msg, ssize_t len) {
        std::vector<int> recipients;
        {
            std::lock_guard<std::mutex> lock(sessions_mutex);
            for (const auto& pair : sessions) {
                if (pair.first != sender_fd) {
                    recipients.push_back(pair.first);
                }
            }
        }
        for (int recipient_fd : recipients) {
            ssize_t bytes_written = write(recipient_fd, msg, len);
            if (bytes_written < 0) {
                std::cerr << "Error writing to client: " << recipient_fd << std::endl;
            }
        }
    }

    int listen_fd;
    int epoll_fd;

    std::vector<std::thread> worker_threads;

    std::unordered_map<int, ClientSession> sessions;
    std::mutex sessions_mutex;
    std::mutex db_file_mutex;

    FileCache file_cache;
};

} // namespace ChatServer

int main() {
    ChatServer::Server server;
    if (server.Initialize()) {
        server.Start();
    }
    server.Shutdown();
    return 0;
}
