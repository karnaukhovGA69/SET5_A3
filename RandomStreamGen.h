#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

class RandomStreamGen {
public:
    RandomStreamGen(std::uint64_t seed,
                    std::size_t streamLen,
                    std::size_t maxStrLen = 30,
                    double dupProb = 0.0)
        : rng_(seed),
          streamLen_(streamLen),
          maxStrLen_(maxStrLen),
          dupProb_(dupProb),
          distLen_(1, static_cast<int>(maxStrLen)),
          distChar_(0, static_cast<int>(kAlphabetSize - 1)),
          dist01_(0.0, 1.0) {}

    std::vector<std::string> generate() {
        std::vector<std::string> s;
        s.reserve(streamLen_);

        for (std::size_t i = 0; i < streamLen_; ++i) {
            if (dupProb_ > 0.0 && !s.empty() && dist01_(rng_) < dupProb_) {
                std::uniform_int_distribution<std::size_t> pickPrev(0, s.size() - 1);
                s.push_back(s[pickPrev(rng_)]);
                continue;
            }

            const int L = distLen_(rng_);
            std::string x;
            x.reserve(static_cast<std::size_t>(L));

            for (int j = 0; j < L; ++j) {
                const std::size_t idx = static_cast<std::size_t>(distChar_(rng_));
                x.push_back(kAlphabet[idx]);
            }

            s.push_back(std::move(x));
        }

        return s;
    }

    std::vector<std::size_t> timeCuts(double step) const {
        std::vector<std::size_t> cuts;
        for (double f = step; f <= 1.0 + 1e-12; f += step) {
            std::size_t idx = static_cast<std::size_t>(
                std::floor(f * static_cast<double>(streamLen_))
            );
            if (idx > streamLen_) idx = streamLen_;
            cuts.push_back(idx);
        }
        std::sort(cuts.begin(), cuts.end());
        cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
        return cuts;
    }

private:
    inline static constexpr const char kAlphabet[] =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    inline static constexpr std::size_t kAlphabetSize = sizeof(kAlphabet) - 1;

    std::mt19937_64 rng_;
    std::size_t streamLen_;
    std::size_t maxStrLen_;
    double dupProb_;

    std::uniform_int_distribution<int> distLen_;
    std::uniform_int_distribution<int> distChar_;
    std::uniform_real_distribution<double> dist01_;
};
