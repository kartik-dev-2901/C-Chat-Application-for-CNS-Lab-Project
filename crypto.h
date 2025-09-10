#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>

// Toy XOR encryption/decryption
inline std::string xorCipher(const std::string &data, const std::string &key) {
    std::string result = data;
    for (size_t i = 0; i < data.size(); i++) {
        result[i] ^= key[i % key.size()];
    }
    return result;
}

#endif
