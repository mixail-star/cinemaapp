#pragma once

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <stdexcept>
#include <string>
#include <vector>


namespace passwordHash
{
    constexpr int ITERATIONS = 600000; 
    constexpr int SALT_LEN = 16;
    constexpr int HASH_LEN = 32;
    constexpr const char *PREFIX = "pbkdf2_sha256";

    inline std::string toHex(const unsigned char *data, size_t len)
    {
        static const char *hex = "0123456789abcdef";
        std::string out;
        out.reserve(len * 2);
        for (size_t i = 0; i < len; ++i)
        {
            out += hex[data[i] >> 4];
            out += hex[data[i] & 0x0F];
        }
        return out;
    }

    inline bool fromHex(const std::string &s, std::vector<unsigned char> &out)
    {
        if (s.empty() || s.size() % 2 != 0)
            return false;
        auto val = [](char c) -> int
        {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            return -1;
        };
        out.clear();
        out.reserve(s.size() / 2);
        for (size_t i = 0; i < s.size(); i += 2)
        {
            int hi = val(s[i]), lo = val(s[i + 1]);
            if (hi < 0 || lo < 0)
                return false;
            out.push_back(static_cast<unsigned char>((hi << 4) | lo));
        }
        return true;
    }

    inline std::vector<unsigned char> derive(const std::string &password,
                                             const std::vector<unsigned char> &salt,
                                             int iterations, int hashLen)
    {
        std::vector<unsigned char> hash(hashLen);
        if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                              salt.data(), static_cast<int>(salt.size()),
                              iterations, EVP_sha256(),
                              hashLen, hash.data()) != 1)
            throw std::runtime_error("PBKDF2 failed");
        return hash;
    }

    // Разбор строки из БД. false -> строка не в нашем формате (например, старый пароль в открытом виде).
    inline bool parse(const std::string &stored, int &iterations,
                      std::vector<unsigned char> &salt, std::vector<unsigned char> &hash)
    {
        std::vector<std::string> parts;
        size_t start = 0, pos;
        while ((pos = stored.find('$', start)) != std::string::npos)
        {
            parts.push_back(stored.substr(start, pos - start));
            start = pos + 1;
        }
        parts.push_back(stored.substr(start));

        if (parts.size() != 4 || parts[0] != PREFIX)
            return false;
        try
        {
            iterations = std::stoi(parts[1]);
        }
        catch (...)
        {
            return false;
        }
        if (iterations < 1 || iterations > 10000000)
            return false;
        return fromHex(parts[2], salt) && fromHex(parts[3], hash);
    }

    inline bool isHashed(const std::string &stored)
    {
        int it;
        std::vector<unsigned char> s, h;
        return parse(stored, it, s, h);
    }

    inline std::string hashPassword(const std::string &password)
    {
        std::vector<unsigned char> salt(SALT_LEN);
        if (RAND_bytes(salt.data(), SALT_LEN) != 1)
            throw std::runtime_error("RAND_bytes failed");

        auto hash = derive(password, salt, ITERATIONS, HASH_LEN);

        return std::string(PREFIX) + "$" + std::to_string(ITERATIONS) + "$" +
               toHex(salt.data(), salt.size()) + "$" + toHex(hash.data(), hash.size());
    }

    inline bool verifyPassword(const std::string &password, const std::string &stored)
    {
        int iterations;
        std::vector<unsigned char> salt, expected;
        if (!parse(stored, iterations, salt, expected))
            return false;

        try
        {
            auto actual = derive(password, salt, iterations, static_cast<int>(expected.size()));
            return CRYPTO_memcmp(actual.data(), expected.data(), expected.size()) == 0;
        }
        catch (...)
        {
            return false;
        }
    }
}
