#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>

// Encrypts plaintext using AES-128-CBC with a key derived from `keyString`.
// Returns Base64-encoded ciphertext so it can be safely sent as text.
std::string encryptMessage(const std::string &plaintext, const std::string &keyString);

// Takes Base64-encoded ciphertext, decrypts using AES-128-CBC and returns plaintext.
std::string decryptMessage(const std::string &cipherBase64, const std::string &keyString);

#endif
