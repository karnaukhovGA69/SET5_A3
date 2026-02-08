#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

class HyperLogLog {
public:
    explicit HyperLogLog(std::uint8_t B)
        : B_(B), m_(0u), regs_() {

        if (B_ == 0u || B_ >= 32u) {
            throw std::invalid_argument("HyperLogLog: B must be in [1..31]");
        }

        m_ = static_cast<std::uint32_t>(1u) << B_;
        regs_.assign(static_cast<std::size_t>(m_), 0u);
    }

    void addHash(std::uint32_t x) {
        const std::uint32_t idx = x >> (32u - B_);
        const std::uint32_t w = x << B_; 

        std::uint8_t rank = 0u;
        if (w == 0u) {
            rank = static_cast<std::uint8_t>((32u - B_) + 1u);
        } else {
            rank = static_cast<std::uint8_t>(clz32(w) + 1u);
        }

        const std::size_t pos = static_cast<std::size_t>(idx);
        regs_[pos] = std::max(regs_[pos], rank);
    }

    double estimate() const {
        const double m = static_cast<double>(m_);
        double Z = 0.0;
        int V = 0;

        for (std::uint8_t r : regs_) {
            Z += std::ldexp(1.0, -static_cast<int>(r));
            if (r == 0u) {
                ++V;
            }
        }

        const double alpha = alphaM();
        double E = alpha * m * m / Z;

        if (E <= 2.5 * m && V > 0) {
            E = m * std::log(m / static_cast<double>(V));
        }

        const double two32 = 4294967296.0; 
        if (E > (two32 / 30.0)) {
            E = -two32 * std::log(1.0 - E / two32);
        }

        return E;
    }

    void reset() {
        std::fill(regs_.begin(), regs_.end(), 0u);
    }

private:
    double alphaM() const {
        if (m_ == 16u) return 0.673;
        if (m_ == 32u) return 0.697;
        if (m_ == 64u) return 0.709;
        return 0.7213 / (1.0 + 1.079 / static_cast<double>(m_));
    }

    static std::uint32_t clz32(std::uint32_t x) {
        if (x == 0u) {
            return 32u;
        }
        std::uint32_t n = 0u;
        while ((x & 0x80000000u) == 0u) {
            ++n;
            x <<= 1u;
        }
        return n;
    }

    std::uint8_t B_;
    std::uint32_t m_;
    std::vector<std::uint8_t> regs_;
};
