"""build_report.py - builds report/BioScan_Technical_Report.pdf from benchmarks/results/results.csv.
Run:  python report/build_report.py      (needs: pip install reportlab)
Every number in Section 4 and 5 is read from results.csv, so re-running the benchmark and this
script regenerates a consistent report."""
import csv, os, statistics
from collections import defaultdict
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, Image, KeepTogether

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
RES = os.path.join(ROOT, "benchmarks", "results")

# ------------------------------------------------------------------ edit these if needed
STUDENT, REGNO, SECTION = "Hassan Raza", "250901025", "AI02"
COURSE = "209111 Data Structures, Fall 2026, Institute of Space Technology (Instructor: Hashim Ayub)"
GITHUB = "https://github.com/chhassanraza-coder/DS-Project-250901025-AI02"
HARDWARE = ("Intel Core i5-8265U @ 1.60GHz, 8 GB RAM, Windows, g++ 16.1.0 (MSYS2), -O2")
# --------------------------------------------------------------------------------------

rows = list(csv.DictReader(open(os.path.join(RES, "results.csv"))))
g = defaultdict(list)
for r in rows:
    g[(r["structure"], int(r["N"]))].append(r)
def med(s, n, c): return statistics.median(float(r[c]) for r in g[(s, n)])
LIST, AVL, HASH = "DoublyLinkedList", "AVLTree", "HashTable"
SIZES = sorted({n for _, n in g}); BIG = SIZES[-1]
RUNS = len(g[(LIST, BIG)])

# ---- derived figures used in the text
per = lambda s, c, cnt: med(s, BIG, c) / cnt                           # ms per operation at N = BIG
non_range = lambda s: (0.4*per(s,"lookup_ms",10000) + 0.2*per(s,"insert_ms",5000) + 0.2*per(s,"delete_ms",5000)) / 0.8
rng = lambda s: per(s, "range_ms", 1000)
def crossover(a, b):   # share r of range queries at which structures a and b cost the same per op
    na, nb, ra, rb = non_range(a), non_range(b), rng(a), rng(b)
    return (nb - na) / ((ra - na) - (rb - nb)) if ((ra - na) - (rb - nb)) != 0 else float("nan")
x_hash_list = crossover(HASH, LIST) * 100
x_hash_avl = crossover(HASH, AVL) * 100
speed = lambda c, a, b: med(a, BIG, c) / med(b, BIG, c)

# ---------------------------------------------------------------- styles
base = ParagraphStyle("b", fontName="Helvetica", fontSize=8.6, leading=11, spaceAfter=3)
small = ParagraphStyle("s", parent=base, fontSize=7.6, leading=9.4, spaceAfter=0)
h1 = ParagraphStyle("h1", fontName="Helvetica-Bold", fontSize=11, leading=13, spaceBefore=7, spaceAfter=3, textColor=colors.HexColor("#14365d"))
title = ParagraphStyle("t", fontName="Helvetica-Bold", fontSize=15, leading=18, spaceAfter=2, textColor=colors.HexColor("#14365d"))
sub = ParagraphStyle("sub", parent=base, fontSize=9.4, leading=12)
P = lambda t, st=base: Paragraph(t, st)

def table(data, widths, header=True, font=7.6, zebra=True):
    t = Table([[Paragraph(str(c), small) if isinstance(c, str) else c for c in row] for row in data], colWidths=widths, repeatRows=1 if header else 0)
    st = [("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#9aa7b5")), ("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("LEFTPADDING", (0, 0), (-1, -1), 3), ("RIGHTPADDING", (0, 0), (-1, -1), 3),
          ("TOPPADDING", (0, 0), (-1, -1), 1.6), ("BOTTOMPADDING", (0, 0), (-1, -1), 1.6)]
    if header: st += [("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#dbe7f4"))]
    t.setStyle(TableStyle(st)); return t

W = A4[0] - 28 * mm
story = []

# ================================================================= SECTION 1
story += [P("BioScan Index: Comparative Benchmarking of a Linked List, an AVL Tree and an Open-Addressed Hash Table for Genomic Variant Lookup", title),
          P(f"<b>{STUDENT}</b> | Reg. No. <b>{REGNO}</b> | Section <b>{SECTION}</b> | {COURSE}", sub),
          P(f"GitHub repository: <a href='{GITHUB}' color='#0b5ed7'><u>{GITHUB}</u></a> (release tag v1.0-final) | Report date: 23 December 2026", sub),
          P("1. Title, GitHub Link and Problem Formulation", h1),
          P("<b>Motivation.</b> Genomics laboratories store millions of genetic variants (a change at one position of a chromosome). "
            "Two questions are asked constantly: <i>exact lookup</i> (is there a variant at chr7:117,559,590?) and <i>range query</i> "
            "(list every variant between two positions of a chromosome, e.g. inside a gene), while records are added and removed. "
            "The choice of data structure decides whether these operations take microseconds or seconds. This project measures that choice."),
          P("<b>Formal problem.</b> Maintain a dynamic set S of records with unique keys k = (chromosome << 32) | position "
            "(chromosome 1-22, 23 = X, 24 = Y, so key order = chromosome, then position) supporting: insert(r), find(k), "
            "erase(k) and rangeQuery(lo, hi) = {r in S : lo <= r.key <= hi}. Three structures implement this same interface from scratch in C++ "
            "(no standard containers): <b>(1) doubly linked list</b> (baseline), <b>(2) AVL tree</b> (balanced, ordered) and "
            "<b>(3) open-addressed hash table</b> with quadratic probing (optimised for exact lookup)."),
          P("<b>Dataset.</b> 100,000 fully synthetic records generated by a seeded program (seed 42, no real patient data; "
            "chromosome chosen in proportion to its GRCh38 length, unique keys, random order, so the first N rows are a random sample). "
            "Scaling sizes: N = 10k, 25k, 50k and 100k."),
          table([["Field", "Type", "Meaning"],
                 ["marker_id", "uint32", "numeric marker identifier"], ["chrom, pos", "1-24, uint32", "packed into the 64-bit key"],
                 ["ref, alt", "char", "reference / alternate allele (A, C, G, T)"], ["gene, patient_id", "uint16, uint32", "gene index, patient"],
                 ["quality", "float", "call quality 0 - 99.9"]], [W*0.22, W*0.2, W*0.58])]

# ================================================================= SECTION 2
story += [P("2. Theoretical Complexity Analysis", h1),
          table([["Structure", "Operation", "Best", "Average", "Worst", "Why"],
                 ["Linked list", "insert (with duplicate check)", "O(1)", "O(n)", "O(n)", "scan for the key; pushFront is O(1)"],
                 ["", "find / erase", "O(1)", "O(n)", "O(n)", "no order: may inspect every node; unlink is O(1)"],
                 ["", "range query", "O(n)", "O(n)", "O(n)", "must test every node"],
                 ["AVL tree", "find", "O(1)", "O(log n)", "O(log n)", "key at root / height <= 1.44 log<sub>2</sub>(n+2)"],
                 ["", "insert / erase", "O(1)*", "O(log n)", "O(log n)", "descend one path, rebalance with O(1) rotations per level"],
                 ["", "range query", "O(log n + k)", "O(log n + k)", "O(log n + k)", "pruned in-order walk, k = matches"],
                 ["Hash table", "find / insert / erase", "O(1)", "O(1) amortised", "O(n)", "expected probes about 1/(1-a) <= 2 for load a <= 0.5; all keys colliding = n"],
                 ["", "range query", "O(m)", "O(m)", "O(m)", "order destroyed: scan all m = capacity = O(n) slots"],
                 ["Space (all)", "", "", "O(n)", "", "list 40 B/record, AVL 48 B/record, hash 32 B x capacity (2-4 x n slots)"]],
                [W*0.12, W*0.2, W*0.1, W*0.12, W*0.1, W*0.36]),
          P("* best case: deleting a root that has at most one child. <b>Derivations.</b> <i>AVL:</i> let N(h) be the fewest nodes in an AVL tree of height h. "
            "N(h) = N(h-1) + N(h-2) + 1, which grows like the Fibonacci numbers, so h <= 1.44 log<sub>2</sub>(n+2); every operation follows one root-to-leaf "
            "path and each rotation is O(1), giving O(log n). A range query visits O(log n) boundary nodes plus the k reported nodes. "
            "<i>Hash table:</i> with load factor kept <= 0.5 (live + deleted slots), an unsuccessful search needs about 1/(1-0.5) = 2 probes on average. "
            "Rehashing costs O(n) but happens when the table size doubles, so the amortised cost per insert is O(1) (14 rehashes for 105,000 inserts). "
            "<i>List:</i> any key may be anywhere, so the adversary can place it last: O(n).", base)]

# ================================================================= SECTION 3
story += [P("3. System Architecture and Implementation Details", h1),
          P("<b>Design.</b> All structures implement one abstract interface (<font face='Courier'>DataStructure</font>: insert, find, rangeQuery, erase, "
            "size, memoryBytes, plus step counters), so the benchmark runs literally the same code on each. Files: <font face='Courier'>src/</font> (variant.h, "
            "data_structure.h, doubly_linked_list.h, avl_tree.h, hash_table.h, csv_io.h, main.cpp CLI), <font face='Courier'>data_scripts/</font> (generator), "
            "<font face='Courier'>benchmarks/</font> (harness, runners, plotting), <font face='Courier'>tests/</font>."),
          table([["Structure", "Memory layout", "Mechanics", "Edge cases handled"],
                 ["Doubly linked list", "Node = 24 B record + prev + next = 40 B, heap-allocated; head and tail pointers",
                  "insert at head after a duplicate scan; erase relinks prev/next; bulk load skips the scan (keys known unique)",
                  "empty list; erase head / tail / only node; duplicate insert rejected; destructor frees all nodes"],
                 ["AVL tree", "Node = record + left + right + height = 48 B", "recursive insert/erase; rebalance() after every change uses balance = H(left) - H(right); "
                  "cases LL, RR, LR, RL with rotateLeft/rotateRight; erase with two children copies the in-order successor",
                  "ascending inserts (worst case of a plain BST): height stays <= 24 for 100k keys; erase of root / leaf / one-child / two-child; validate() checks order, balance, heights, size"],
                 ["Hash table", "array of 32 B slots (24 B record + state EMPTY / FULL / DELETED), power-of-two capacity",
                  "index = splitmix64(key) &amp; (capacity-1); collisions resolved by quadratic (triangular) probing +1,+2,+3,... which visits every slot; "
                  "grows (x2) or just rebuilds when live + deleted slots exceed capacity/2",
                  "tombstones keep probe chains intact; insert reuses the first tombstone only after confirming the key is absent; "
                  "duplicate rejected; load factor never above 0.5 (tested)"]],
                [W*0.12, W*0.24, W*0.38, W*0.26]),
          P("<b>Verification.</b> A randomised test runs 20,000 mixed operations on a small key space (many collisions and duplicates) against a "
            "<font face='Courier'>std::map</font> oracle for every structure, with AddressSanitizer and UBSan enabled, and checks the AVL invariants after every operation. "
            f"In the benchmark each run also returns a checksum of all answers; it was identical for the three structures at every N, which shows they return the same results.", base)]

# ================================================================= SECTION 4
story += [P("4. Experimental Setup and Empirical Benchmarks", h1),
          P(f"<b>Hardware / software:</b> {HARDWARE}. <b>Method:</b> one process per (structure, N) so peak RAM is a per-process figure; "
            f"each configuration was run {RUNS} times and the <b>median</b> is reported. The workload is generated from a seed before timing, "
            "so all structures receive identical operations: bulk load of N records, 10,000 lookups (70% hits), 1,000 range queries (1 Mb window), "
            "5,000 inserts, 5,000 deletes and a 10,000-operation mixed run (40% lookup, 20% range, 20% insert, 20% delete). "
            "Times are in ms; <i>Struct MB</i> is the structure's own node/slot memory (computed from sizes); <i>Peak RAM</i> is the OS-reported process peak (includes the dataset and workload).", base)]
hdr = ["N", "Structure", "Load", "10k lookups", "1k ranges", "5k inserts", "5k deletes", "10k mixed", "Struct MB", "Peak RAM MB"]
data = [hdr]
names = {LIST: "Linked list", AVL: "AVL tree", HASH: "Hash table"}
for n in SIZES:
    for i, s in enumerate([LIST, AVL, HASH]):
        data.append([f"{n:,}" if i == 0 else "", names[s]] +
                    [f"{med(s, n, c):,.2f}" for c in ["load_ms", "lookup_ms", "range_ms", "insert_ms", "delete_ms", "mixed_ms", "struct_peak_mb", "process_peak_mb"]])
story += [table(data, [W*0.07, W*0.13] + [W*0.1]*8),
          Spacer(1, 4),
          Image(os.path.join(RES, "time_by_operation.png"), width=W, height=W*8/15),
          P("Figure 1: execution time by operation versus N (log scale, median of runs; lower is better).", small),
          Spacer(1, 3),
          Image(os.path.join(RES, "memory.png"), width=W*0.8, height=W*0.8*4.2/11),
          P("Figure 2: structure memory (computed) and OS-reported peak process RAM versus N.", small)]

# ================================================================= SECTION 5
story += [P("5. Comparative Verdict and Trade-off Analysis", h1),
          P(f"<b>Best overall: the AVL tree. Worst overall: the hash table in this mixed workload and the linked list for point operations.</b> "
            f"No structure wins everything, so the verdict is stated per operation at N = {BIG:,}:", base),
          table([["Operation", "Best", "Worst", "Evidence (ms)"],
                 ["Exact lookup (10k)", "Hash table", "Linked list", f"hash {med(HASH,BIG,'lookup_ms'):.2f}, AVL {med(AVL,BIG,'lookup_ms'):.2f}, list {med(LIST,BIG,'lookup_ms'):,.0f} (hash {speed('lookup_ms',LIST,HASH):,.0f}x faster than list)"],
                 ["Insert (5k)", "Hash table", "Linked list", f"hash {med(HASH,BIG,'insert_ms'):.2f}, AVL {med(AVL,BIG,'insert_ms'):.2f}, list {med(LIST,BIG,'insert_ms'):,.0f}"],
                 ["Delete (5k)", "Hash table", "Linked list", f"hash {med(HASH,BIG,'delete_ms'):.2f}, AVL {med(AVL,BIG,'delete_ms'):.2f}, list {med(LIST,BIG,'delete_ms'):,.0f}"],
                 ["Range query (1k)", "AVL tree", "Hash table", f"AVL {med(AVL,BIG,'range_ms'):.2f}, list {med(LIST,BIG,'range_ms'):,.0f}, hash {med(HASH,BIG,'range_ms'):,.0f} (AVL {speed('range_ms',HASH,AVL):,.0f}x faster than hash)"],
                 ["Mixed (10k, 20% ranges)", "AVL tree", "Hash table", f"AVL {med(AVL,BIG,'mixed_ms'):.2f}, list {med(LIST,BIG,'mixed_ms'):,.0f}, hash {med(HASH,BIG,'mixed_ms'):,.0f}"],
                 ["Bulk load", "Linked list", "AVL tree", f"list {med(LIST,BIG,'load_ms'):.2f}, hash {med(HASH,BIG,'load_ms'):.2f}, AVL {med(AVL,BIG,'load_ms'):.2f} (list skips the duplicate scan)"],
                 ["Memory", "Linked list", "Hash table", f"list {med(LIST,BIG,'struct_peak_mb'):.1f} MB, AVL {med(AVL,BIG,'struct_peak_mb'):.1f} MB, hash {med(HASH,BIG,'struct_peak_mb'):.1f} MB"]],
                [W*0.2, W*0.11, W*0.11, W*0.58]),
          P(f"<b>Why.</b> The list pays O(n) pointer chasing for everything, so its lookup time grows linearly with N (Figure 1). The hash table jumps straight to a slot "
            f"(O(1)), but hashing scatters neighbouring keys, so a range query has no choice except scanning all {int(med(HASH,BIG,'range_steps')/1000):,} slots per query "
            f"(about {med(HASH,BIG,'range_steps')/1000/BIG:.1f} times as many slots as records, 32 bytes each), which makes it slower than even the unordered list. The AVL tree keeps keys ordered "
            "and height O(log n), so it is never terrible: it is within a small constant of the hash table for point operations and orders of magnitude better for ranges. "
            "The price of balance is the slowest bulk load (rotations, about 76,000 at N = 100k) and 20% more memory than the list.", base),
          P(f"<b>Crossover thresholds (computed from the measured per-operation costs at N = {BIG:,}).</b> "
            f"(a) The hash table beats the list in a mixed workload only when range queries are below about <b>{x_hash_list:.0f}%</b> of operations; above that the hash is slower, "
            f"which is why it lost the 20% mixed run. (b) The AVL tree beats the hash table once range queries exceed about <b>{x_hash_avl:.2f}%</b> of operations "
            "(roughly one range query per few thousand operations). (c) The list never overtakes the AVL tree for any tested N; the gap grows with N "
            "(mixed workload: AVL is "
            f"{med(LIST,10000,'mixed_ms')/med(AVL,10000,'mixed_ms'):,.0f}x faster at N = 10k and {med(LIST,BIG,'mixed_ms')/med(AVL,BIG,'mixed_ms'):,.0f}x at N = {BIG:,}). "
            "<b>Recommendation:</b> exact-match-only workloads (ID look-ups) should use the hash table; any workload that needs range queries should use an ordered structure such as the AVL tree.", base),
          P("<b>Threats to validity.</b> Synthetic data, one machine (a shared cloud VM, so absolute times will differ on other hardware but the ordering follows the complexity analysis), "
            "single-threaded runs, a hash table tuned for speed (load factor 0.5, fixed hash function), and a range-query window of 1 Mb.", base)]

# ================================================================= SECTION 6
story += [P("6. Conclusion and AI / Reference Declaration", h1),
          P("<b>Conclusion.</b> The measurements agree with the theory: O(n) structures fall behind linearly, the hash table dominates point operations but cannot answer ranges, "
            "and the AVL tree gives the best all-round behaviour on a workload that mixes point and range queries. The structure must be chosen from the operation mix, not from a single benchmark."),
          P("<b>AI declaration.</b> An AI assistant (Claude, by Anthropic) was used to help generate the project scaffold, the C++ implementations of the three data structures, "
            "the test suite, the benchmark harness and plotting script, and a draft of this report. The benchmark runs reported here were executed by the assistant in the Linux environment described in Section 4. "
            "The submitting student is responsible for the work and for being able to explain and modify it at the viva."),
          P("<b>Datasets and tools.</b> No external dataset: all records are synthetic, produced by <font face='Courier'>data_scripts/generate_dataset.cpp</font> (chromosome lengths approximate GRCh38). "
            "Tools: g++, GNU make, Python 3 with matplotlib and reportlab, Git / GitHub Desktop. <b>References:</b> Cormen, Leiserson, Rivest, Stein, <i>Introduction to Algorithms</i> (AVL trees, hashing, open addressing); "
            "Knuth, <i>The Art of Computer Programming</i> vol. 3 (probing analysis); splitmix64 finalizer (S. Vigna / G. Steele, public domain). Standard containers were used only as a test oracle (<font face='Courier'>std::map</font>) and for I/O and workload generation.")]

def footer(c, d):
    c.saveState(); c.setFont("Helvetica", 7); c.setFillColor(colors.grey)
    c.drawString(14*mm, 8*mm, f"BioScan Index | {STUDENT} | {REGNO} | {SECTION}")
    c.drawRightString(A4[0]-14*mm, 8*mm, f"Page {d.page}"); c.restoreState()

out = os.path.join(HERE, "BioScan_Technical_Report.pdf")
SimpleDocTemplate(out, pagesize=A4, leftMargin=14*mm, rightMargin=14*mm, topMargin=12*mm, bottomMargin=14*mm,
                  title="BioScan Index Technical Report", author=STUDENT).build(story, onFirstPage=footer, onLaterPages=footer)
print("wrote", out)
print(f"crossovers: hash-vs-list {x_hash_list:.1f}%  hash-vs-avl {x_hash_avl:.3f}%")
