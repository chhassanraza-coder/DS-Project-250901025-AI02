# Roadmap, commit plan and deadlines (delete before submitting if you like)

Submission: Wed 23 Dec 2026, 11:59 PM. Viva: Thu 24 Dec. Today: Sun 13 Dec -> 10 days.

## Daily plan
| Day | Goal |
|---|---|
| Dec 13 | Push this scaffold; understand every line of the list + interface; commit 1-4 |
| Dec 14-16 | **AVL tree** (insert, 4 rotations, delete, in-order range query) + run tests |
| Dec 17-18 | **Hash table** (quadratic probing, tombstones, rehash at load > 0.5) + run tests |
| Dec 19-20 | Benchmark harness: N=10k/25k/50k/100k, 10k+ mixed ops, time + memory CSV |
| Dec 21 | Plots (Python matplotlib or Excel) and the verdict |
| Dec 22 | Report (6 sections, 1-5 pages), README table, tag v1.0-final |
| Dec 23 | Final checks, submit ZIP + repo URL. Viva practice. |

## Commit plan (12-15 meaningful commits, feature branches merged by pull request)
1. `chore: initial repo structure, .gitignore, README`
2. `feat: Variant record and composite (chromosome, position) key`
3. `feat: DataStructure interface`
4. `feat(data): seeded synthetic dataset generator + CSV loader`
5. `feat/list: doubly linked list`
6. `test: randomized conformance test against std::map`
7. `feat: interactive CLI driver`
8. `feat/avl-tree: AVL node, insert, rotations`
9. `feat/avl-tree: AVL delete + range query`
10. `feat/hash-table: quadratic probing insert/find`
11. `feat/hash-table: tombstone delete + rehash`
12. `feat/benchmark-suite: timing harness + CSV export`
13. `feat/benchmark-suite: memory measurement + stress workload`
14. `docs: plots and benchmark table in README`
15. `docs: technical report` then tag `v1.0-final`

## Git commands
```
git init -b main
git remote add origin https://github.com/<you>/DS-Project-<RegNo>-<Section>.git
git add .gitignore README.md && git commit -m "chore: initial repo structure, .gitignore, README"
git checkout -b feat/avl-tree          # one branch per feature, merge by Pull Request
git tag v1.0-final && git push --tags  # at submission
```
Repository name MUST be `DS-Project-<RegNo>-<Section>`. Keep it private until Dec 23, then make it public
or invite the instructor.
