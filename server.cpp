#include "common.h"

struct Client {
    int socket;
    std::string username;
};

std::vector<Client> clients;
std::mutex clients_mutex;

void sendToClient(int client_socket, const std::string &msg) {
    send(client_socket, msg.c_str(), msg.size(), 0);
}

void broadcastMessage(const std::string &message, int sender) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (auto &client : clients) {
        if (client.socket != sender) {
            sendToClient(client.socket, message);
        }
    }
}

int findClientSocket(const std::string &username) {
    for (auto &client : clients) {
        if (client.username == username) return client.socket;
    }
    return -1;
}

void handleClient(int client_socket) {
    char buffer[BUFFER_SIZE];
    std::string username;

    // First message must be username
    memset(buffer, 0, BUFFER_SIZE);
    int bytes_received = recv(client_socket, buffer, BUFFER_SIZE, 0);
    if (bytes_received <= 0) {
        close(client_socket);
        return;
    }
    username = std::string(buffer, bytes_received);

    // Send handshake acknowledgment
    send(client_socket, HANDSHAKE_CODE, strlen(HANDSHAKE_CODE), 0);

    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.push_back({client_socket, username});
    }

    std::cout << username << " joined the chat.\n";

    // Main loop
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_socket, buffer, BUFFER_SIZE, 0);
        if (bytes_received <= 0) {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.erase(std::remove_if(clients.begin(), clients.end(),
                                         [&](const Client &c){ return c.socket == client_socket; }),
                                         clients.end());
            close(client_socket);
            std::cout << username << " disconnected.\n";
            break;
        }

        std::string message(buffer, bytes_received);

        // Private message format: /pm <user> <encrypted>
        if (message.rfind("/pm ", 0) == 0) {
            size_t space1 = message.find(' ', 4);
            if (space1 != std::string::npos) {
                std::string target = message.substr(4, space1 - 4);
                std::string encrypted = message.substr(space1 + 1);

                int target_socket = findClientSocket(target);
                if (target_socket != -1) {
                    sendToClient(target_socket, "[PM from " + username + "] " + encrypted);
                } else {
                    sendToClient(client_socket, "User not found.\n");
                }
            }
        } else {
            // Normal broadcast
            std::string out = "[" + username + "] " + message;
            std::cout << out << "\n";
            broadcastMessage(out, client_socket);
        }
    }
}

int main() {
    int server_fd, client_socket;
    sockaddr_in server_addr{}, client_addr{};
    socklen_t addr_len = sizeof(client_addr);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    std::cout << "Server listening on port " << PORT << "...\n";

    while (true) {
        client_socket = accept(server_fd, (sockaddr*)&client_addr, &addr_len);
        if (client_socket < 0) {
            perror("accept");
            continue;
        }
        std::thread(handleClient, client_socket).detach();
    }

    close(server_fd);
    return 0;
}
