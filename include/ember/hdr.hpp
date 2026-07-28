#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace ember {
// Compact log-bucketed histogram: 64 major buckets x 16 sub-buckets.
// Accurate to ~6% across ns..seconds in fixed memory, O(1) record.
struct HdrHistogram {
    static constexpr int MAJ = 64, SUB = 16;
    std::array<uint64_t, MAJ * SUB> buckets{};
    uint64_t count = 0;

    void record(uint64_t v) {
        int hi = v ? 63 - __builtin_clzll(v) : 0;
        int sub = hi >= 4 ? (int)((v >> (hi - 4)) & (SUB - 1)) : 0;
        buckets[std::min(hi, MAJ - 1) * SUB + sub]++; count++;
    }
    uint64_t value_at(int hi, int sub) const {
        uint64_t base = hi ? (1ull << hi) : 0;
        return base + (hi >= 4 ? ((uint64_t)sub << (hi - 4)) : 0);
    }
    uint64_t percentile(double p) const {
        uint64_t target = (uint64_t)std::ceil(p / 100.0 * count), seen = 0;
        for (int hi = 0; hi < MAJ; ++hi)
            for (int sub = 0; sub < SUB; ++sub) {
                seen += buckets[hi * SUB + sub];
                if (seen >= target) return value_at(hi, sub);
            }
        return 0;
    }
};
}  // namespace ember
