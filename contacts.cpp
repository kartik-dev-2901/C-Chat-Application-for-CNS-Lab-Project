#include "common.h"

// Load contacts into map
std::map<std::string, std::string> loadContacts(const std::string &filename) {
    std::map<std::string, std::string> contacts;
    std::ifstream file(filename);
    if (file.is_open()) {
        std::string name, ip;
        while (file >> name >> ip) {
            contacts[name] = ip;
        }
    }
    return contacts;
}

// Save contacts sorted
void saveContacts(const std::map<std::string, std::string> &contacts, const std::string &filename) {
    std::ofstream file(filename, std::ios::trunc);
    for (auto &p : contacts) {
        file << p.first << " " << p.second << "\n";
    }
}

void listContacts(const std::map<std::string, std::string> &contacts) {
    if (contacts.empty()) {
        std::cout << "No contacts stored.\n";
        return;
    }
    std::cout << "\n==== CONTACTS ====\n";
    int i = 1;
    for (auto &p : contacts) {
        std::cout << i++ << ". " << p.first << " -> " << p.second << "\n";
    }
}

void addContact(std::map<std::string, std::string> &contacts) {
    std::string name, ip;
    std::cout << "Enter name: ";
    std::cin >> name;
    std::cout << "Enter IP: ";
    std::cin >> ip;
    contacts[name] = ip;
    std::cout << "Contact added.\n";
}

void updateContact(std::map<std::string, std::string> &contacts) {
    std::string name, ip;
    std::cout << "Enter name to update: ";
    std::cin >> name;
    if (contacts.find(name) == contacts.end()) {
        std::cout << "Contact not found.\n";
        return;
    }
    std::cout << "Enter new IP: ";
    std::cin >> ip;
    contacts[name] = ip;
    std::cout << "Contact updated.\n";
}

void removeContact(std::map<std::string, std::string> &contacts) {
    std::string name;
    std::cout << "Enter name to remove: ";
    std::cin >> name;
    if (contacts.erase(name)) {
        std::cout << "Contact removed.\n";
    } else {
        std::cout << "Contact not found.\n";
    }
}

int main() {
    auto contacts = loadContacts("contacts.txt");

    while (true) {
        std::cout << "\n==== CONTACTS MENU ====\n";
        std::cout << "1. List contacts\n";
        std::cout << "2. Add contact\n";
        std::cout << "3. Update contact\n";
        std::cout << "4. Remove contact\n";
        std::cout << "5. Exit\n";
        std::cout << "Select option: ";

        int choice;
        std::cin >> choice;

        switch (choice) {
            case 1: listContacts(contacts); break;
            case 2: addContact(contacts); saveContacts(contacts, "contacts.txt"); break;
            case 3: updateContact(contacts); saveContacts(contacts, "contacts.txt"); break;
            case 4: removeContact(contacts); saveContacts(contacts, "contacts.txt"); break;
            case 5: saveContacts(contacts, "contacts.txt"); return 0;
            default: std::cout << "Invalid option.\n"; break;
        }
    }
}
