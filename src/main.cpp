// main.cpp - interactive CLI for loading datasets and querying a chosen structure.
// "bench" runs the same stress workload on all three structures and writes a CSV log.
#include <algorithm>
#include <chrono>
#include <fstream>
#include <random>
#include <iostream>
#include <sstream>
#include "csv_io.h"
#include "factory.h"

using namespace std;

static void help() {
    cout <<
        "Commands:\n"
        "  use <list|avl|hash>             choose the data structure (current is reset)\n"
        "  load <file.csv> [maxRows]       load a dataset into the current structure\n"
        "  find <chrom> <pos>              exact lookup (chrom 1-22, X, Y)\n"
        "  range <chrom> <start> <end>     all variants in a chromosomal range\n"
        "  insert <chrom> <pos> <ref> <alt>   add a variant\n"
        "  delete <chrom> <pos>            remove a variant\n"
        "  stats                           size, estimated memory, work counter\n"
        "  bench [out.csv]                 10,000 mixed ops on all structures (load a dataset first)\n"
        "  help | quit\n";
}

static void printVariant(const Variant& v) {
    cout << "  chr" << chromName(chromOf(v.key)) << ":" << posOf(v.key)
              << "  marker=" << v.markerId << "  " << v.ref << ">" << v.alt
              << "  gene=" << v.gene << "  patient=" << v.patientId << "  q=" << v.quality << "\n";
}

// Same seed for every structure, so each one receives identical operations.
static void runBench(const vector<Variant>& data, const string& outPath) {
    ofstream out(outPath);
    if (!out) { cout << "cannot write " << outPath << "\n"; return; }
    const string header = "structure,N,load_ms,mixed_ms,memory_mb,checksum";
    out << header << "\n";
    cout << header << "\n";
    vector<size_t> sizes;
    for (size_t n : {10000, 25000, 50000, 100000}) if (n <= data.size()) sizes.push_back(n);
    if (sizes.empty()) sizes.push_back(data.size());

    for (size_t n : sizes) {
        vector<Variant> rows(data.begin(), data.begin() + n);
        for (const string& name : structureNames()) {
            auto s = makeStructure(name);
            auto t0 = chrono::steady_clock::now();
            s->load(rows);
            auto t1 = chrono::steady_clock::now();
            mt19937 rng(42);
            unsigned long long checksum = 0;
            for (int i = 0; i < 10000; ++i) {
                uint64_t key = rows[rng() % n].key;
                int op = rng() % 10;
                if (op < 4) checksum += s->find(key, nullptr);                  // 40% lookup
                else if (op < 6) checksum += s->rangeQuery(key, key + 1000000, nullptr);  // 20% range
                else if (op < 8) {                                              // 20% insert
                    Variant v = rows[rng() % n];
                    v.key += 1 + rng() % 1000;
                    checksum += s->insert(v);
                }
                else checksum += s->erase(key);                                 // 20% delete
            }
            auto t2 = chrono::steady_clock::now();
            ostringstream line;
            line << s->name() << "," << n << ","
                 << chrono::duration<double, milli>(t1 - t0).count() << ","
                 << chrono::duration<double, milli>(t2 - t1).count() << ","
                 << s->memoryBytes() / (1024.0 * 1024.0) << "," << checksum;
            out << line.str() << "\n";
            cout << line.str() << endl;
        }
    }
    cout << "saved " << outPath << "\n";
}

int main() {
    string current = "list";
    unique_ptr<DataStructure> ds = makeStructure(current);
    cout << "BioScan Index - genomic variant lookup benchmark. Type 'help'.\n";

    vector<Variant> data;   // last loaded dataset, reused by "bench"
    string line;
    while (cout << "bioscan(" << current << ")> ", getline(cin, line)) {
        istringstream in(line);
        string cmd;
        if (!(in >> cmd)) continue;

        if (cmd == "quit" || cmd == "exit") break;
        else if (cmd == "help") help();
        else if (cmd == "use") {
            string name; in >> name;
            auto next = makeStructure(name);
            if (!next) { cout << "unknown structure. available:"; for (auto& s : structureNames()) cout << " " << s; cout << "\n"; }
            else { ds = move(next); current = name; cout << "now using " << ds->name() << " (empty)\n"; }
        }
        else if (cmd == "load") {
            string path; size_t maxRows = 0;
            in >> path >> maxRows;
            vector<Variant> rows;
            if (!loadCsv(path, rows, maxRows)) { cout << "cannot open " << path << "\n"; continue; }
            ds->clear(); ds->resetSteps();
            auto t0 = chrono::steady_clock::now();
            ds->load(rows);
            data = rows;
            double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
            cout << "loaded " << ds->size() << " records in " << ms << " ms\n";
        }
        else if (cmd == "find") {
            string c; uint32_t pos = 0; in >> c >> pos;
            unsigned chrom = parseChrom(c);
            if (!chrom) { cout << "bad chromosome\n"; continue; }
            Variant v; ds->resetSteps();
            if (ds->find(makeKey(chrom, pos), &v)) { cout << "found (" << ds->steps() << " steps):\n"; printVariant(v); }
            else cout << "not found (" << ds->steps() << " steps)\n";
        }
        else if (cmd == "range") {
            string c; uint32_t a = 0, b = 0; in >> c >> a >> b;
            unsigned chrom = parseChrom(c);
            if (!chrom || a > b) { cout << "usage: range <chrom> <start> <end>\n"; continue; }
            vector<Variant> out; ds->resetSteps();
            size_t n = ds->rangeQuery(makeKey(chrom, a), makeKey(chrom, b), &out);
            sort(out.begin(), out.end(), [](const Variant& x, const Variant& y) { return x.key < y.key; });
            cout << n << " variants (" << ds->steps() << " steps)\n";
            for (size_t i = 0; i < out.size() && i < 10; ++i) printVariant(out[i]);
            if (out.size() > 10) cout << "  ... " << out.size() - 10 << " more\n";
        }
        else if (cmd == "insert") {
            string c; uint32_t pos = 0; char ref = 'A', alt = 'C'; in >> c >> pos >> ref >> alt;
            unsigned chrom = parseChrom(c);
            if (!chrom) { cout << "bad chromosome\n"; continue; }
            Variant v{makeKey(chrom, pos), 0, 0, 0, ref, alt, 0.0f};
            cout << (ds->insert(v) ? "inserted\n" : "already exists\n");
        }
        else if (cmd == "delete") {
            string c; uint32_t pos = 0; in >> c >> pos;
            unsigned chrom = parseChrom(c);
            if (!chrom) { cout << "bad chromosome\n"; continue; }
            cout << (ds->erase(makeKey(chrom, pos)) ? "deleted\n" : "not found\n");
        }
        else if (cmd == "stats") {
            cout << ds->name() << ": " << ds->size() << " records, ~"
                      << ds->memoryBytes() / (1024.0 * 1024.0) << " MB, work counter " << ds->steps()
                      << ", " << ds->auxName() << " " << ds->aux() << "\n";
        }
        else if (cmd == "bench") {
            string path = "bench_log.csv"; in >> path;
            if (data.empty()) cout << "load a dataset first\n";
            else runBench(data, path);
        }
        else cout << "unknown command (type 'help')\n";
    }
    return 0;
}
