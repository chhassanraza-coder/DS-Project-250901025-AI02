// benchmark.cpp - runs ONE (structure, N) configuration and prints ONE CSV row.
//
//   ./benchmark <list|avl|hash> <N> <dataset.csv> [seed]     -> one CSV row
//   ./benchmark --header-only                                -> CSV header
//
// Every structure receives the IDENTICAL workload (generated from the seed before any
// timing starts), so the only difference between rows is the data structure itself.
// Phases (all timed separately, in ms):
//   load    bulk-load the first N dataset records
//   lookup  10,000 exact lookups (70% hits, 30% misses)
//   range   1,000 range queries, each a 1 Mb window on one chromosome
//   insert  5,000 inserts of new keys
//   delete  5,000 deletes of existing keys
//   mixed   10,000 interleaved ops: 40% lookup, 20% range, 20% insert, 20% delete
// One process per run keeps "peak RAM" meaningful (it is a per-process maximum).
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <unordered_set>
#ifdef _WIN32
  #define NOMINMAX
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  #include <psapi.h>
  static double peakRssMb() {
      PROCESS_MEMORY_COUNTERS pmc;
      return GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc) ? pmc.PeakWorkingSetSize / 1048576.0 : 0.0;
  }
#elif defined(__linux__)
  #include <sys/resource.h>
  static double peakRssMb() { rusage u; getrusage(RUSAGE_SELF, &u); return u.ru_maxrss / 1024.0; }
#else
  static double peakRssMb() { return 0.0; }      // unsupported platform: column will read 0
#endif

#include "../src/csv_io.h"
#include "../src/factory.h"

using namespace std;

static const uint32_t kChromLen[24] = {          // approx. GRCh38 chromosome lengths
    248956422, 242193529, 198295559, 190214555, 181538259, 170805979, 159345973, 145138636,
    138394717, 133797422, 135086622, 133275309, 114364328, 107043718, 101991189, 90338345,
    83257441,  80373285,  58617616,  64444167,  46709983,  50818468,  156040895, 57227415};
#undef DELETE
enum OpType { LOOKUP, RANGE, INSERT, DELETE };
struct Op { OpType type; uint64_t a, b; };      // a = key (or range lo), b = range hi

static constexpr int kLookups = 10000, kRanges = 1000, kInserts = 5000, kDeletes = 5000, kMixed = 10000;
static constexpr uint32_t kRangeWindow = 1000000;   // 1 Mb

struct Phase { double ms = 0; uint64_t steps = 0; };

class Workload {
public:
    vector<Op> lookups, ranges, inserts, deletes, mixed;

    Workload(const vector<Variant>& data, uint64_t seed) : rng_(seed) {
        total_ = 0;
        for (int i = 0; i < 24; ++i) { total_ += kChromLen[i]; cum_[i] = total_; }
        for (const auto& v : data) { live_.push_back(v.key); present_.insert(v.key); }

        for (int i = 0; i < kLookups; ++i) lookups.push_back(makeLookup());
        for (int i = 0; i < kRanges; ++i)  ranges.push_back(makeRange());
        for (int i = 0; i < kInserts; ++i) inserts.push_back(makeInsert());
        for (int i = 0; i < kDeletes; ++i) deletes.push_back(makeDelete());
        for (int i = 0; i < kMixed; ++i) {
            unsigned r = static_cast<unsigned>(rng_() % 10);
            mixed.push_back(r < 4 ? makeLookup() : r < 6 ? makeRange() : r < 8 ? makeInsert() : makeDelete());
        }
    }
private:
    mt19937_64 rng_;
    uint64_t total_, cum_[24];
    vector<uint64_t> live_;                  // keys currently in the structure (simulated)
    unordered_set<uint64_t> present_;        // same set, for fast membership (workload generation only)

    uint64_t randomKey() {
        uint64_t r = rng_() % total_;
        unsigned c = static_cast<unsigned>(upper_bound(cum_, cum_ + 24, r) - cum_) + 1;
        return makeKey(c, 1 + static_cast<uint32_t>(rng_() % kChromLen[c - 1]));
    }
    uint64_t newKey() { uint64_t k; do { k = randomKey(); } while (present_.count(k)); return k; }

    Op makeLookup() {
        if (!live_.empty() && rng_() % 10 < 7) return {LOOKUP, live_[rng_() % live_.size()], 0};   // hit
        return {LOOKUP, newKey(), 0};                                                               // miss
    }
    Op makeRange() {
        uint64_t k = randomKey();
        unsigned c = chromOf(k);
        uint64_t end = min<uint64_t>(static_cast<uint64_t>(posOf(k)) + kRangeWindow, kChromLen[c - 1]);
        return {RANGE, k, makeKey(c, static_cast<uint32_t>(end))};
    }
    Op makeInsert() { uint64_t k = newKey(); present_.insert(k); live_.push_back(k); return {INSERT, k, 0}; }
    Op makeDelete() {
        if (live_.empty()) return {LOOKUP, newKey(), 0};
        size_t i = rng_() % live_.size();
        uint64_t k = live_[i];
        live_[i] = live_.back(); live_.pop_back();
        present_.erase(k);
        return {DELETE, k, 0};
    }
};

static uint32_t g_markerCounter = 5000000;

// Executes one operation and returns a number that is added to a checksum.
// All structures must produce the SAME checksum for the same N: that proves they agree.
static uint64_t run(DataStructure& ds, const Op& op, vector<Variant>& scratch) {
    switch (op.type) {
        case LOOKUP: { Variant v; return ds.find(op.a, &v) ? v.markerId : 0; }
        case RANGE: {
            scratch.clear();
            size_t n = ds.rangeQuery(op.a, op.b, &scratch);
            uint64_t sum = n;
            for (const auto& v : scratch) sum += v.markerId;       // order-independent
            return sum;
        }
        case INSERT: return ds.insert(Variant{op.a, g_markerCounter++, 1, 0, 'A', 'C', 0.0f}) ? 1 : 0;
        case DELETE: return ds.erase(op.a) ? 1 : 0;
    }
    return 0;
}

static Phase timePhase(DataStructure& ds, const vector<Op>& ops, uint64_t& checksum,
                       vector<Variant>& scratch, double& structPeakMb) {
    ds.resetSteps();
    auto t0 = chrono::steady_clock::now();
    for (const auto& op : ops) checksum += run(ds, op, scratch);
    Phase p;
    p.ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
    p.steps = ds.steps();
    structPeakMb = max(structPeakMb, ds.memoryBytes() / 1048576.0);
    return p;
}

int main(int argc, char** argv) {
    if (argc >= 2 && strcmp(argv[1], "--header-only") == 0) {
        puts("structure,N,load_ms,lookup_ms,range_ms,insert_ms,delete_ms,mixed_ms,"
                  "load_steps,lookup_steps,range_steps,insert_steps,delete_steps,mixed_steps,"
                  "aux_name,aux_count,struct_peak_mb,process_peak_mb,checksum");
        return 0;
    }
    if (argc < 4) {
        fprintf(stderr, "usage: %s <list|avl|hash> <N> <dataset.csv> [seed]\n       %s --header-only\n", argv[0], argv[0]);
        return 1;
    }
    const string name = argv[1];
    const size_t N = strtoull(argv[2], nullptr, 10);
    const uint64_t seed = argc >= 5 ? strtoull(argv[4], nullptr, 10) : 42;

    vector<Variant> data;
    if (!loadCsv(argv[3], data, N) || data.size() < N) {
        fprintf(stderr, "could not read %zu rows from %s (got %zu)\n", N, argv[3], data.size());
        return 1;
    }
    auto ds = makeStructure(name);
    if (!ds) { fprintf(stderr, "unknown structure '%s'\n", name.c_str()); return 1; }

    Workload w(data, seed ^ (N * 0x9E3779B97F4A7C15ULL));     // identical for every structure at a given N
    vector<Variant> scratch;
    uint64_t checksum = 0;
    double structPeak = 0;

    Phase load, lookup, range, insert, del, mixed;
    {   // load
        ds->resetSteps();
        auto t0 = chrono::steady_clock::now();
        ds->load(data);
        load.ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
        load.steps = ds->steps();
        structPeak = max(structPeak, ds->memoryBytes() / 1048576.0);
        checksum += ds->size();
    }
    lookup = timePhase(*ds, w.lookups, checksum, scratch, structPeak);
    range  = timePhase(*ds, w.ranges,  checksum, scratch, structPeak);
    insert = timePhase(*ds, w.inserts, checksum, scratch, structPeak);
    del    = timePhase(*ds, w.deletes, checksum, scratch, structPeak);
    mixed  = timePhase(*ds, w.mixed,   checksum, scratch, structPeak);
    checksum += ds->size();

    printf("%s,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu,%llu,%llu,%s,%llu,%.3f,%.3f,%llu\n",
                ds->name(), N, load.ms, lookup.ms, range.ms, insert.ms, del.ms, mixed.ms,
                (unsigned long long)load.steps, (unsigned long long)lookup.steps, (unsigned long long)range.steps,
                (unsigned long long)insert.steps, (unsigned long long)del.steps, (unsigned long long)mixed.steps,
                ds->auxName(), (unsigned long long)ds->aux(), structPeak, peakRssMb(), (unsigned long long)checksum);
    return 0;
}
