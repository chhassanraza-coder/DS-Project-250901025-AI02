// csv_io.h - dataset reading/writing. Plain C stdio for speed on 100k+ rows.
// Columns: marker_id,chrom,pos,ref,alt,gene,patient_id,quality
#pragma once
#include <cstdio>
#include <string>
#include <vector>
#include "variant.h"

inline bool loadCsv(const std::string& path, std::vector<Variant>& out, size_t maxRows = 0) {
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) return false;
    char line[256];
    bool first = true;
    while (std::fgets(line, sizeof line, f)) {
        if (first) { first = false; if (line[0] < '0' || line[0] > '9') continue; } // skip header
        unsigned marker, chrom, pos, gene, patient;
        char ref, alt;
        float q;
        if (std::sscanf(line, "%u,%u,%u,%c,%c,%u,%u,%f", &marker, &chrom, &pos, &ref, &alt, &gene, &patient, &q) != 8)
            continue;                                  // skip malformed rows
        Variant v{makeKey(chrom, pos), marker, patient, static_cast<uint16_t>(gene), ref, alt, q};
        out.push_back(v);
        if (maxRows && out.size() >= maxRows) break;
    }
    std::fclose(f);
    return true;
}

inline bool saveCsv(const std::string& path, const std::vector<Variant>& rows) {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    std::fprintf(f, "marker_id,chrom,pos,ref,alt,gene,patient_id,quality\n");
    for (const auto& v : rows)
        std::fprintf(f, "%u,%u,%u,%c,%c,%u,%u,%.1f\n", v.markerId, chromOf(v.key), posOf(v.key),
                     v.ref, v.alt, v.gene, v.patientId, v.quality);
    std::fclose(f);
    return true;
}
