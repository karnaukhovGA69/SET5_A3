#pragma once

#include <cstdint>
#include <string>

class HashFuncGen {
public:
    explicit HashFuncGen(std::uint32_t seed = 2166136261u) : seed_(seed) {}

    std::uint32_t operator()(const std::string& s) const {
        std::uint32_t h = seed_;
        for (unsigned char c : s) {
            h ^= static_cast<std::uint32_t>(c);
            h *= 16777619u;
        }

        h ^= (h >> 16);
        h *= 0x7feb352du;
        h ^= (h >> 15);
        h *= 0x846ca68bu;
        h ^= (h >> 16);

        return h;
    }

private:
    std::uint32_t seed_;
};
