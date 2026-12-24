# Benchmark summary (median of repeated runs)


## N = 10,000

| Structure | load ms | lookup ms | range ms | insert ms | delete ms | mixed ms | struct MB | peak RAM MB | aux |
|---|---|---|---|---|---|---|---|---|---|
| DoublyLinkedList | 0.80 | 241.14 | 53.67 | 242.08 | 147.41 | 447.47 | 0.57 | 6.95 | none 0 |
| AVLTree | 2.98 | 0.77 | 0.28 | 1.64 | 1.34 | 2.37 | 0.69 | 7.10 | rotations 14180 |
| HashTable | 1.78 | 0.26 | 200.88 | 0.17 | 0.11 | 400.23 | 2.00 | 9.16 | rehashes 12 |

## N = 25,000

| Structure | load ms | lookup ms | range ms | insert ms | delete ms | mixed ms | struct MB | peak RAM MB | aux |
|---|---|---|---|---|---|---|---|---|---|
| DoublyLinkedList | 1.58 | 684.47 | 156.91 | 676.60 | 300.34 | 1087.66 | 1.14 | 8.64 | none 0 |
| AVLTree | 7.84 | 1.02 | 0.45 | 1.93 | 1.80 | 3.39 | 1.37 | 9.13 | rotations 24617 |
| HashTable | 3.09 | 0.27 | 395.17 | 0.12 | 0.07 | 820.12 | 2.00 | 10.18 | rehashes 12 |

## N = 50,000

| Structure | load ms | lookup ms | range ms | insert ms | delete ms | mixed ms | struct MB | peak RAM MB | aux |
|---|---|---|---|---|---|---|---|---|---|
| DoublyLinkedList | 4.33 | 2066.65 | 615.57 | 2714.04 | 760.00 | 2878.39 | 2.10 | 11.76 | none 0 |
| AVLTree | 18.14 | 0.98 | 0.56 | 2.03 | 1.75 | 3.57 | 2.52 | 12.54 | rotations 42072 |
| HashTable | 7.04 | 0.31 | 980.89 | 0.28 | 0.15 | 1844.41 | 4.00 | 15.09 | rehashes 13 |

## N = 100,000

| Structure | load ms | lookup ms | range ms | insert ms | delete ms | mixed ms | struct MB | peak RAM MB | aux |
|---|---|---|---|---|---|---|---|---|---|
| DoublyLinkedList | 6.78 | 5720.27 | 966.26 | 5180.86 | 2566.41 | 10305.77 | 4.00 | 17.77 | none 0 |
| AVLTree | 64.52 | 3.27 | 2.93 | 5.13 | 3.90 | 11.31 | 4.81 | 19.45 | rotations 76415 |
| HashTable | 13.04 | 0.53 | 1856.73 | 0.28 | 0.22 | 3541.86 | 8.00 | 24.84 | rehashes 14 |

## Ranking at N = 100,000 (1 = fastest)

| Operation | DoublyLinkedList | AVLTree | HashTable | Best | Worst |
|---|---|---|---|---|---|
| Bulk load | 6.78 (#1) | 64.52 (#3) | 13.04 (#2) | **DoublyLinkedList** | **AVLTree** |
| 10,000 lookups | 5720.27 (#3) | 3.27 (#2) | 0.53 (#1) | **HashTable** | **DoublyLinkedList** |
| 1,000 range queries | 966.26 (#2) | 2.93 (#1) | 1856.73 (#3) | **AVLTree** | **HashTable** |
| 5,000 inserts | 5180.86 (#3) | 5.13 (#2) | 0.28 (#1) | **HashTable** | **DoublyLinkedList** |
| 5,000 deletes | 2566.41 (#3) | 3.90 (#2) | 0.22 (#1) | **HashTable** | **DoublyLinkedList** |
| 10,000 mixed ops | 10305.77 (#3) | 11.31 (#1) | 3541.86 (#2) | **AVLTree** | **DoublyLinkedList** |
| Structure memory | 4.00 (#1) | 4.81 (#2) | 8.00 (#3) | **DoublyLinkedList** | **HashTable** |
