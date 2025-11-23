#include "common.h"
#include "crypto.h"

std::string username;
std::string secret_key = "superkey"; // AES key

// Load contacts
std::map<std::string, std::string> loadContacts(const std::string &filename) {
    std::map<std::string, std::string> contacts;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Could not open contacts.txt\n";
        return contacts;
    }
    std::string name, ip;
    while (file >> name >> ip) {
        contacts[name] = ip;
    }
    return contacts;
}

void receiveMessages(int sock) {
    char buffer[BUFFER_SIZE];

    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(sock, buffer, BUFFER_SIZE, 0);

        if (bytes_received <= 0) {
            std::cout << "Disconnected from server.\n";
            close(sock);
            exit(0);
        }

        std::string msg(buffer, bytes_received);

        // -----------------------------------------------------
        // HANDLE PRIVATE MESSAGE
        // -----------------------------------------------------
        if (msg.find("[PM from") == 0) {

            size_t pos = msg.find("] ");
            if (pos != std::string::npos) {
                std::string encrypted = msg.substr(pos + 2);
                std::string decrypted = decryptMessage(encrypted, secret_key);

                std::string header = msg.substr(0, pos + 2);

                std::cout << "\n" << header << decrypted << "\n> ";
                std::cout.flush();

                // Extract sender username for /seen
                size_t fromStart = header.find("[PM from ");
                if (fromStart != std::string::npos) {
                    fromStart += 9; // skip "[PM from "
                    size_t fromEnd = header.find(']', fromStart);

                    if (fromEnd != std::string::npos) {
                        std::string fromUser = header.substr(fromStart,
                                                             fromEnd - fromStart);
                        std::string seenCmd = "/seen " + fromUser;
                        send(sock, seenCmd.c_str(), seenCmd.size(), 0);
                    }
                }

                continue;
            }
        }

        // -----------------------------------------------------
        // HANDLE SYSTEM & TYPING MESSAGES
        // -----------------------------------------------------
        if (msg.find("[System]") == 0 ||
            msg.find("[Typing]") == 0) {

            std::cout << "\n" << msg << "\n> ";
            std::cout.flush();
            continue;
        }

        // -----------------------------------------------------
        // NORMAL MESSAGE
        // -----------------------------------------------------
        std::cout << "\n" << msg << "\n> ";
        std::cout.flush();
    }
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ./client <ContactName> <YourUsername>\n";
        return 1;
    }

    std::string contactName = argv[1];
    username = argv[2];

    auto contacts = loadContacts("contacts.txt");
    if (contacts.find(contactName) == contacts.end()) {
        std::cerr << "Contact not found: " << contactName << "\n";
        return 1;
    }

    std::string serverIP = contacts[contactName];

    // Create socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, serverIP.c_str(), &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        exit(EXIT_FAILURE);
    }

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        exit(EXIT_FAILURE);
    }

    // Send username
    send(sock, username.c_str(), username.size(), 0);

    // Expect handshake
    char ack[BUFFER_SIZE];
    memset(ack, 0, BUFFER_SIZE);
    int bytes = recv(sock, ack, BUFFER_SIZE, 0);

    if (bytes <= 0 || std::string(ack, bytes) != HANDSHAKE_CODE) {
        std::cerr << "Handshake failed. Invalid server.\n";
        close(sock);
        return 1;
    }

    std::cout << "Connected successfully to " 
              << contactName 
              << " as " 
              << username 
              << "\n";

    std::thread(receiveMessages, sock).detach();

    // ---------------------------------------------------------
    // MAIN SEND LOOP (Typing + PM + Normal messages)
    // ---------------------------------------------------------
    std::string msg;

    while (true) {
        std::cout << "> ";
        std::cout.flush();

        // Send typing notification
        std::string typingCmd = "/typing_all";
        send(sock, typingCmd.c_str(), typingCmd.size(), 0);

        std::getline(std::cin, msg);

        if (msg == "/quit") break;

        // PRIVATE MESSAGE
        if (msg.rfind("/pm ", 0) == 0) {
            size_t space1 = msg.find(' ', 4);
            if (space1 != std::string::npos) {

                std::string target = msg.substr(4, space1 - 4);
                std::string plaintext = msg.substr(space1 + 1);

                std::string encrypted = encryptMessage(plaintext, secret_key);

                std::string out = "/pm " + target + " " + encrypted;
                send(sock, out.c_str(), out.size(), 0);
                continue;
            }
        }

        // NORMAL MESSAGE
        send(sock, msg.c_str(), msg.size(), 0);
    }

    close(sock);
    return 0;
}
