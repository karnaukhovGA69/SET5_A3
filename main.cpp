#include "HashFuncGen.h"
#include "HyperLogLog.h"
#include "RandomStreamGen.h"

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

static double mean(const std::vector<double>& v) {
    double s = 0.0;
    for (double x : v) s += x;
    return s / static_cast<double>(v.size());
}

static double stdevSample(const std::vector<double>& v) {
    if (v.size() < 2) return 0.0;
    const double m = mean(v);
    double s2 = 0.0;
    for (double x : v) {
        const double d = x - m;
        s2 += d * d;
    }
    return std::sqrt(s2 / static_cast<double>(v.size() - 1));
}

int main() {
    const std::size_t streams = 30;
    const std::size_t N = 200000;
    const double step = 0.1;
    const double dupProb = 0.2;

    const std::uint8_t B = 12;
    const std::uint32_t hashSeed = 1234567u;

    HashFuncGen hasher(hashSeed);
    RandomStreamGen gen(42u, N, 30u, dupProb);

    const std::vector<std::size_t> cuts = gen.timeCuts(step);

    std::vector<std::vector<double>> allEst(cuts.size());
    std::vector<std::vector<double>> allExact(cuts.size());

    for (std::size_t s = 0; s < streams; ++s) {
        std::vector<std::string> stream = gen.generate();

        HyperLogLog hll(B);
        std::unordered_set<std::string> exactSet;
        exactSet.reserve(N * 2);

        std::size_t cutIdx = 0;
        for (std::size_t i = 0; i < N; ++i) {
            const std::string& x = stream[i];

            hll.addHash(hasher(x));
            exactSet.insert(x);

            while (cutIdx < cuts.size() && (i + 1) == cuts[cutIdx]) {
                const double est = hll.estimate();
                const double ex = static_cast<double>(exactSet.size());

                allEst[cutIdx].push_back(est);
                allExact[cutIdx].push_back(ex);

                cutIdx++;
            }
        }
    }

    const std::string outPath = std::string(PROJECT_SRC_DIR) + "/hll_results.csv";
    std::ofstream out(outPath);

    out << "frac,mean_exact,mean_est,std_est\n";

    for (std::size_t i = 0; i < cuts.size(); ++i) {
        const double frac = static_cast<double>(cuts[i]) / static_cast<double>(N);

        const double meanExact = mean(allExact[i]);
        const double meanEst = mean(allEst[i]);
        const double stdEst = stdevSample(allEst[i]);

        out << std::fixed << std::setprecision(6)
            << frac << "," << meanExact << "," << meanEst << "," << stdEst << "\n";
    }

    out.close();
    std::cout << "Saved: hll_results.csv\n";
    return 0;
}
