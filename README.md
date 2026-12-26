# B-tree Indexer

A disk-backed B-tree index for fixed-length records, implemented in C++ with
manual binary file I/O. The project supports indexed search and insertion,
including leaf redistribution, node splitting, root splitting, and free-node
recycling.

## Assignment scope

- Search records by key.
- Insert records using their key and byte offset.
- Redistribute keys between sibling leaves when possible.
- Split leaves and internal nodes when redistribution cannot resolve overflow.
- Keep the logical root at Node 1.
- Display the index-file contents.

Deletion is excluded from this assignment.

## Shared storage contract

The storage layer is defined in [`btree_storage.h`](btree_storage.h).

- The file contains exactly 11 integers per node: a status integer followed by
  five `(key, reference)` pairs.
- Status `-1` means empty, `0` means leaf, and `1` means non-leaf/internal.
- Node `0` is the free-list header node; its second integer stores the first
  empty-node index.
- Every empty node stores the next empty-node index in its second integer.
- `CreateIndexFileFile(filename, numberOfRecords)` pre-allocates the complete
  file and links all empty nodes before insertion begins.
- Use `ReadNode`, `WriteNode`, and `AllocateNode` instead of
  calculating byte positions themselves.

## Current implementation

The storage layer is implemented in:

- [`btree_storage.h`](btree_storage.h) - shared structures and interfaces.
- [`btree_storage.cpp`](btree_storage.cpp) - file initialization, node I/O,
  and free-node allocation.
- [`btree_storage_test.cpp`](btree_storage_test.cpp) - initialization,
  serialization, allocation, and free-list reuse tests.

The search and insertion operations are implemented in:

- [`btree_ops.h`](btree_ops.h) - public assignment function declarations.
- [`btree_ops.cpp`](btree_ops.cpp) - search, insertion, redistribution,
  internal-node updates, and node splitting.
- [`btree_ops_test.cpp`](btree_ops_test.cpp) - search and basic insertion tests.
- [`btree_redistribution_test.cpp`](btree_redistribution_test.cpp) -
  redistribution and overflow test cases.

The interactive program is in [`main.cpp`](main.cpp). It creates an index file,
inserts records, searches for keys, and displays the node contents.

## Build and test

Requires a C++17 compiler such as `g++`.

### Build and run the program

From the project directory, compile and start the interactive program:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    main.cpp btree_storage.cpp btree_ops.cpp -o btree.exe
.\btree.exe
```

The menu provides the following options:

1. Create an index file and choose its number of node records.
2. Insert a key and byte offset.
3. Search for a key.
4. Display all index-file nodes.
5. Choose `0` to exit.

When creating a file, choose `10` or more nodes to match the assignment
examples.

### Example input for the PDF sequence

Copy and paste this input into `btree.exe` to create a 10-node file and run
the complete insertion sequence from the assignment:

```text
1
10
2
3
12
2
7
24
2
10
48
2
24
60
2
14
72
2
19
84
2
30
96
2
15
108
2
1
120
2
5
132
2
2
144
2
8
156
2
9
168
2
6
180
2
4
192
2
11
204
2
12
216
2
13
228
2
17
240
2
18
252
2
16
264
2
0
276
4
0
```

### Run the storage test

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_storage_test.cpp -o btree_storage_test.exe
.\btree_storage_test.exe
```

Expected output:

```text
Member 1 storage tests passed
```

Search and basic insertion are in `btree_ops.cpp`. Leaf redistribution is
integrated into the full-leaf insertion path.

### Redistribution and leaf overflow

When a leaf is full, insertion builds a temporary sorted list of six
`(key, byte offset)` pairs. It checks the immediate left sibling under the same
parent first, then the immediate right sibling. If a sibling has space, the
smallest pair moves left or the largest pair moves right. The original leaf
keeps five pairs, and no node is allocated.

Internal entries are `(maximum key in child, child node index)` pairs.
Redistribution updates both affected maxima, preserves the existing child
references, and propagates any increase in the parent's maximum to ancestors.
Insertion returns the node that actually contains the new key, even when the
new pair moves to a sibling. Duplicate keys are rejected before redistribution.

If no adjacent sibling has room (or the root itself is a leaf), insertion
attempts to split the overflowing node. I/O failures are handled separately
and must not trigger splitting. Multi-node writes are not transactional; the
existing storage layer does not provide crash recovery.

Run the search/insertion and redistribution tests from this directory:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_ops.cpp btree_ops_test.cpp -o btree_ops_test.exe
.\btree_ops_test.exe
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_ops.cpp btree_redistribution_test.cpp -o btree_redistribution_test.exe
.\btree_redistribution_test.exe
```

The redistribution tests seed valid trees directly. The `Insert: 6, 180`
fixture starts with leaves
`[2, 3, 5, 7, 10]` and `[14, 24]`. After insertion they contain
`[2, 3, 5, 6, 7]` and `[10, 14, 24]`, with parent maxima `7` and `24`.
This is a representative fixture; the full assignment example is not included
in this repository. Other cases cover left/right redistribution, a full left
sibling, both siblings having space, ancestor updates, duplicate rejection,
and overflow with no available sibling. All redistribution fixtures use an
exhausted free list to verify that no split or allocation is needed.

### Run the extended assignment test

The extended test uses the complete PDF insertion sequence, verifies every
record can be found, and confirms duplicate and missing-key behavior:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_ops.cpp btree_extended_test.cpp -o btree_extended_test.exe
.\btree_extended_test.exe
```
