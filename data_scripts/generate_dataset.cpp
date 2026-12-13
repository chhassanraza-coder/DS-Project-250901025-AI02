// generate_dataset.cpp - seeded synthetic variant generator (no real patient data).
// Usage: ./gen <num_records> <seed> <out.csv>
// Rows are written in RANDOM order with UNIQUE (chrom,pos) keys, so the first N rows of
// the 100k file are a random sample: benchmarks at N=10k/25k/50k use that prefix.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <unordered_set>
#include "../src/csv_io.h"

// Approximate chromosome lengths (GRCh38, in base pairs): chr1..22, X, Y.
static const uint32_t kChromLen[24] = {
    248956422, 242193529, 198295559, 190214555, 181538259, 170805979, 159345973, 145138636,
    138394717, 133797422, 135086622, 133275309, 114364328, 107043718, 101991189, 90338345,
    83257441,  80373285,  58617616,  64444167,  46709983,  50818468,  156040895, 57227415};

int main(int argc, char** argv) {
    if (argc != 4) { std::fprintf(stderr, "usage: %s <num_records> <seed> <out.csv>\n", argv[0]); return 1; }
    const size_t n = std::strtoull(argv[1], nullptr, 10);
    const uint64_t seed = std::strtoull(argv[2], nullptr, 10);

    std::mt19937_64 rng(seed);
    // Pick chromosomes in proportion to their length.
    std::vector<uint64_t> cum(24);
    uint64_t total = 0;
    for (int i = 0; i < 24; ++i) { total += kChromLen[i]; cum[i] = total; }

    const char bases[4] = {'A', 'C', 'G', 'T'};
    std::unordered_set<uint64_t> used;
    used.reserve(n * 2);
    std::vector<Variant> rows;
    rows.reserve(n);

    while (rows.size() < n) {
        uint64_t r = rng() % total;
        unsigned c = static_cast<unsigned>(std::upper_bound(cum.begin(), cum.end(), r) - cum.begin()) + 1;
        uint32_t pos = 1 + static_cast<uint32_t>(rng() % kChromLen[c - 1]);
        uint64_t key = makeKey(c, pos);
        if (!used.insert(key).second) continue;                 // keep keys unique

        char ref = bases[rng() % 4], alt;
        do { alt = bases[rng() % 4]; } while (alt == ref);
        Variant v;
        v.key = key;
        v.markerId = static_cast<uint32_t>(1000000 + rows.size());
        v.patientId = static_cast<uint32_t>(1 + rng() % 5000);
        v.gene = static_cast<uint16_t>((c * 7919u + pos / 100000u) % 20000u);   // gene ~ 100 kb region
        v.ref = ref; v.alt = alt;
        v.quality = static_cast<float>(rng() % 1000) / 10.0f;
        rows.push_back(v);
    }
    if (!saveCsv(argv[3], rows)) { std::fprintf(stderr, "cannot write %s\n", argv[3]); return 1; }
    std::printf("wrote %zu records to %s (seed %llu)\n", rows.size(), argv[3], (unsigned long long)seed);
    return 0;
}
