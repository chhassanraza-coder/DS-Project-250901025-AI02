// variant.h - the record stored by every data structure in BioScan.
#pragma once
#include <cstdint>
#include <string>

using namespace std;

// One genomic variant. Records are uniquely identified by (chromosome, position),
// packed into a single 64-bit KEY so every structure compares one integer:
//   key = (chromosome << 32) | position
// Chromosomes: 1..22, 23 = X, 24 = Y.
// Because chromosome sits in the high bits, sorting by key sorts by chromosome
// first, then position. That makes "all variants in chr7:1,000,000-2,000,000"
// a simple key range [makeKey(7,1000000), makeKey(7,2000000)].
struct Variant {
    uint64_t key;        // packed (chromosome, position)
    uint32_t markerId;   // numeric marker ID (like an rsID number)
    uint32_t patientId;
    uint16_t gene;       // gene index
    char     ref;        // reference allele: A, C, G or T
    char     alt;        // alternate allele
    float    quality;    // 0 - 99.9
};

inline uint64_t makeKey(unsigned chrom, uint32_t pos) {
    return (static_cast<uint64_t>(chrom) << 32) | pos;
}
inline unsigned chromOf(uint64_t key) { return static_cast<unsigned>(key >> 32); }
inline uint32_t posOf(uint64_t key)   { return static_cast<uint32_t>(key & 0xFFFFFFFFu); }

inline string chromName(unsigned c) {
    if (c == 23) return "X";
    if (c == 24) return "Y";
    return to_string(c);
}
// Returns 0 if the text is not a valid chromosome.
inline unsigned parseChrom(const string& s) {
    if (s == "X" || s == "x") return 23;
    if (s == "Y" || s == "y") return 24;
    try {
        int v = stoi(s);
        return (v >= 1 && v <= 22) ? static_cast<unsigned>(v) : 0;
    } catch (...) { return 0; }
}
