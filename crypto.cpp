#include "crypto.h"
#include "crypto_lib/aes.h"

#include <vector>
#include <cstdint>
#include <stdexcept>

// ---------- simple Base64 encoder/decoder (for text-safe transport) ----------

static const char b64_table[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static std::string base64Encode(const std::vector<uint8_t> &data) {
    std::string out;
    size_t i = 0;
    while (i < data.size()) {
        uint32_t octet_a = i < data.size() ? data[i++] : 0;
        uint32_t octet_b = i < data.size() ? data[i++] : 0;
        uint32_t octet_c = i < data.size() ? data[i++] : 0;

        uint32_t triple = (octet_a << 16) | (octet_b << 8) | octet_c;

        out.push_back(b64_table[(triple >> 18) & 0x3F]);
        out.push_back(b64_table[(triple >> 12) & 0x3F]);
        out.push_back(i - 1 > data.size() ? '=' : b64_table[(triple >> 6) & 0x3F]);
        out.push_back(i > data.size() ? '=' : b64_table[triple & 0x3F]);
    }
    // The above padding logic is a bit clunky; use a clearer version instead:

    out.clear();
    i = 0;
    while (i < data.size()) {
        uint32_t octet_a = data[i++];
        uint32_t octet_b = (i < data.size()) ? data[i++] : 0;
        uint32_t octet_c = (i < data.size()) ? data[i++] : 0;

        uint32_t triple = (octet_a << 16) | (octet_b << 8) | octet_c;

        out.push_back(b64_table[(triple >> 18) & 0x3F]);
        out.push_back(b64_table[(triple >> 12) & 0x3F]);
        out.push_back((i - 1) > data.size() ? '=' : b64_table[(triple >> 6) & 0x3F]);
        out.push_back(i > data.size() ? '=' : b64_table[triple & 0x3F]);
    }

    // Fix padding properly:
    size_t mod = data.size() % 3;
    if (mod == 1) {
        out[out.size() - 1] = '=';
        out[out.size() - 2] = '=';
    } else if (mod == 2) {
        out[out.size() - 1] = '=';
    }

    return out;
}

static std::vector<uint8_t> base64Decode(const std::string &input) {
    auto decode_char = [](char c) -> int {
        if ('A' <= c && c <= 'Z') return c - 'A';
        if ('a' <= c && c <= 'z') return c - 'a' + 26;
        if ('0' <= c && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        if (c == '=') return -1;
        return -2; // invalid
    };

    std::vector<uint8_t> out;
    int val = 0;
    int valb = -8;
    for (unsigned char c : input) {
        int d = decode_char(c);
        if (d == -2) continue;      // skip invalid
        if (d == -1) {              // padding
            break;
        }
        val = (val << 6) + d;
        valb += 6;
        if (valb >= 0) {
            out.push_back((uint8_t)((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return out;
}

// ---------- very simple key derivation: turn any string into 16-byte AES key ----------

static void deriveKey16(const std::string &keyString, uint8_t key[16]) {
    for (int i = 0; i < 16; ++i) key[i] = 0;

    if (keyString.empty()) return;

    for (size_t i = 0; i < keyString.size(); ++i) {
        key[i % 16] ^= (uint8_t)keyString[i];
    }
}

// For demo: fixed 16-byte IV (in real systems use random IV per message)
static void getFixedIv(uint8_t iv[16]) {
    const uint8_t fixed[16] = {
        0x10, 0x23, 0x45, 0x67,
        0x89, 0xAB, 0xCD, 0xEF,
        0x01, 0x12, 0x34, 0x56,
        0x78, 0x9A, 0xBC, 0xDE
    };
    for (int i = 0; i < 16; ++i) iv[i] = fixed[i];
}

// ---------- PKCS#7-style padding helpers ----------

static void pkcs7Pad(std::vector<uint8_t> &data) {
    size_t padLen = 16 - (data.size() % 16);
    if (padLen == 0) padLen = 16;
    for (size_t i = 0; i < padLen; ++i) {
        data.push_back((uint8_t)padLen);
    }
}

static void pkcs7Unpad(std::vector<uint8_t> &data) {
    if (data.empty()) return;
    uint8_t padLen = data.back();
    if (padLen == 0 || padLen > 16 || padLen > data.size()) {
        // invalid padding, keep as-is or throw
        return;
    }
    for (size_t i = 0; i < padLen; ++i) {
        if (data[data.size() - 1 - i] != padLen) {
            // invalid padding pattern
            return;
        }
    }
    data.resize(data.size() - padLen);
}

// ---------- Public API ----------

std::string encryptMessage(const std::string &plaintext, const std::string &keyString) {
    uint8_t key[16];
    uint8_t iv[16];
    deriveKey16(keyString, key);
    getFixedIv(iv);

    // copy plaintext bytes
    std::vector<uint8_t> buffer(plaintext.begin(), plaintext.end());

    // pad to multiple of 16 bytes
    pkcs7Pad(buffer);

    // AES-128-CBC encrypt in-place
    AES_ctx ctx;
    AES_init_ctx_iv(&ctx, key, iv);
    AES_CBC_encrypt_buffer(&ctx, buffer.data(), buffer.size());

    // Base64 encode for safe sending over text sockets
    return base64Encode(buffer);
}

std::string decryptMessage(const std::string &cipherBase64, const std::string &keyString) {
    uint8_t key[16];
    uint8_t iv[16];
    deriveKey16(keyString, key);
    getFixedIv(iv);

    // Base64 decode
    std::vector<uint8_t> buffer = base64Decode(cipherBase64);
    if (buffer.empty()) return std::string();

    // AES-128-CBC decrypt in-place
    AES_ctx ctx;
    AES_init_ctx_iv(&ctx, key, iv);
    AES_CBC_decrypt_buffer(&ctx, buffer.data(), buffer.size());

    // remove padding
    pkcs7Unpad(buffer);

    return std::string(buffer.begin(), buffer.end());
}
