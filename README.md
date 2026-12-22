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

The final integrated build will be added when Members 2-4 contribute their
search, redistribution, splitting, and display modules.
