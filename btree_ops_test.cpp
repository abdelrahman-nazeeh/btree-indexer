#include "btree_ops.h"

#include <cassert>
#include <cstdio>
#include <iostream>

using namespace std;

int main() {
    constexpr const char* testFile = "member2_ops_test.idx";
    btree::CreateIndexFileFile(testFile, 10);

    // Search on empty tree should return -1.
    assert(btree::SearchARecord(testFile, 10) == -1);

    // Insert the first 5 keys from the assignment example (unsorted order).
    assert(btree::InsertNewRecordAtIndex(testFile, 3, 12) == 1);
    assert(btree::InsertNewRecordAtIndex(testFile, 7, 24) == 1);
    assert(btree::InsertNewRecordAtIndex(testFile, 10, 48) == 1);
    assert(btree::InsertNewRecordAtIndex(testFile, 24, 60) == 1);
    assert(btree::InsertNewRecordAtIndex(testFile, 14, 72) == 1);

    // Duplicate key should be rejected.
    assert(btree::InsertNewRecordAtIndex(testFile, 10, 999) == -1);

    // Verify Node 0 free-list head moved to 2 and Node 1 matches the PDF example.
    fstream file;
    assert(btree::OpenIndexFile(testFile, file));
    assert(btree::GetFirstFreeNodeIndex(file) == 2);

    btree::Node root{};
    assert(btree::ReadNode(file, 1, root));
    assert(root.leafStatus == btree::kLeafNode);
    assert(root.keys[0] == 3 && root.references[0] == 12);
    assert(root.keys[1] == 7 && root.references[1] == 24);
    assert(root.keys[2] == 10 && root.references[2] == 48);
    assert(root.keys[3] == 14 && root.references[3] == 72);
    assert(root.keys[4] == 24 && root.references[4] == 60);
    btree::CloseIndexFile(file);

    // Verify search finds all inserted keys and returns -1 for missing keys.
    assert(btree::SearchARecord(testFile, 3) == 12);
    assert(btree::SearchARecord(testFile, 7) == 24);
    assert(btree::SearchARecord(testFile, 10) == 48);
    assert(btree::SearchARecord(testFile, 14) == 72);
    assert(btree::SearchARecord(testFile, 24) == 60);
    assert(btree::SearchARecord(testFile, 5) == -1);
    assert(btree::SearchARecord(testFile, 99) == -1);

    // A full root leaf splits; 19 lands in the right child (node 3).
    assert(btree::InsertNewRecordAtIndex(testFile, 19, 84) == 3);
    assert(btree::SearchARecord(testFile, 19) == 84);

    remove(testFile);
    cout << "Member 2 search and basic insertion tests passed\n";
    return 0;
}
