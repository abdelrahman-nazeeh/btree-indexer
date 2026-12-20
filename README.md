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

- Node index `0` is reserved as the null/sentinel index.
- The root is always Node `1`.
- Each node stores up to five keys, five record byte offsets, and six child
  indexes.
- Leaves use `nextLeaf`; free nodes use `nextFree`.
- The file header stores the format metadata, root index, free-list head, and
  next unused node index.
- Members should use `ReadNode`, `WriteNode`, and `AllocateNode` instead of
  calculating file offsets themselves.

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
