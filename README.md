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

Deletion is not part of the current implementation scope.

## Team responsibilities

| Member | Responsibility |
| --- | --- |
| 1 | File creation, node layout, binary read/write helpers, and node allocation |
| 2 | Search and insertion into a non-full leaf |
| 3 | Leaf redistribution and parent separator updates |
| 4 | Leaf/internal/root splitting and index-file display |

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
- Members should use `ReadNode`, `WriteNode`, and `AllocateNode` instead of
  calculating byte positions themselves.

## Current implementation

Member 1's storage layer is implemented in:

- [`btree_storage.h`](btree_storage.h) - shared structures and interfaces.
- [`btree_storage.cpp`](btree_storage.cpp) - file initialization, node I/O,
  and free-node allocation.
- [`btree_storage_test.cpp`](btree_storage_test.cpp) - initialization,
  serialization, allocation, and free-list reuse tests.

## Build and test

Requires a C++17 compiler such as `g++`.

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_storage_test.cpp -o btree_storage_test.exe
.\btree_storage_test.exe
```

Expected output:

```text
Member 1 storage tests passed
```

Member 2's search and basic insertion are in `btree_ops.cpp`. Member 3's
leaf redistribution is integrated into its full-leaf insertion path.

### Member 3: redistribution and leaf overflow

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
returns `-1` without changing the tree. Member 4 should add splitting at the
remaining TODO after `RedistributeLeaf` returns `NoSpace`. I/O failures are
handled separately and must not trigger splitting. Multi-node writes are not
transactional; the existing storage layer does not provide crash recovery.

Run the search/insertion and redistribution tests from this directory:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_ops.cpp btree_ops_test.cpp -o btree_ops_test.exe
.\btree_ops_test.exe
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror `
    btree_storage.cpp btree_ops.cpp btree_redistribution_test.cpp -o btree_redistribution_test.exe
.\btree_redistribution_test.exe
```

The redistribution tests seed valid trees directly because splitting is not
implemented yet. The `Insert: 6, 180` fixture starts with leaves
`[2, 3, 5, 7, 10]` and `[14, 24]`. After insertion they contain
`[2, 3, 5, 6, 7]` and `[10, 14, 24]`, with parent maxima `7` and `24`.
This is a representative fixture; the full assignment example is not included
in this repository. Other cases cover left/right redistribution, a full left
sibling, both siblings having space, ancestor updates, duplicate rejection,
and overflow with no available sibling. All redistribution fixtures use an
exhausted free list to verify that no split or allocation is needed.

Leaf/internal/root splitting and index-file display remain Member 4's work.
