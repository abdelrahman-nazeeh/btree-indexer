#include "btree_ops.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <vector>

using namespace std;
using namespace btree;

namespace {
constexpr const char* kFile = "member3_redistribution_test.idx";

vector<char> FileBytes() {
    ifstream file(kFile, ios::binary);
    return vector<char>(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
}

// Seed a valid post-split tree because Member 4's splitting is not implemented.
// Exactly enough nodes are allocated: redistribution must work without free nodes.
void CheckCase(const vector<vector<int>>& before, int key, int offset,
               const vector<vector<int>>& after, int expectedPosition,
               bool deep = false) {
    const int firstLeaf = deep ? 4 : 2;
    const int nodeCount = firstLeaf + static_cast<int>(before.size());
    CreateIndexFileFile(kFile, nodeCount);
    fstream file;
    assert(OpenIndexFile(kFile, file));
    for (int i = 1; i < nodeCount; ++i) {
        assert(AllocateNode(file, i < firstLeaf ? kInternalNode : kLeafNode) == i);
    }
    map<int, int> records;
    Node parent = EmptyNode();
    parent.leafStatus = kInternalNode;
    for (int i = 0; i < static_cast<int>(before.size()); ++i) {
        Node leaf = EmptyNode();
        leaf.leafStatus = kLeafNode;
        for (int j = 0; j < static_cast<int>(before[i].size()); ++j) {
            const int existingKey = before[i][j];
            leaf.keys[j] = existingKey;
            leaf.references[j] = existingKey * 17 + 3;
            records[existingKey] = leaf.references[j];
        }
        assert(WriteNode(file, firstLeaf + i, leaf));
        parent.keys[i] = before[i].back();
        parent.references[i] = firstLeaf + i;
    }
    assert(WriteNode(file, firstLeaf - 1, parent));
    for (int i = firstLeaf - 2; i >= 1; --i) {
        Node ancestor = EmptyNode();
        ancestor.leafStatus = kInternalNode;
        ancestor.keys[0] = before.back().back();
        ancestor.references[0] = i + 1;
        assert(WriteNode(file, i, ancestor));
    }
    assert(GetFirstFreeNodeIndex(file) == -1);
    CloseIndexFile(file);
    const auto original = FileBytes();

    const int expectedNode = expectedPosition < 0 ? -1 : firstLeaf + expectedPosition;
    assert(InsertNewRecordAtIndex(kFile, key, offset) == expectedNode);
    if (expectedPosition < 0) {
        assert(FileBytes() == original);
    } else {
        records[key] = offset;
    }
    assert(FileBytes().size() == original.size());
    for (const auto& record : records) {
        assert(SearchARecord(kFile, record.first) == record.second);
    }
    assert(SearchARecord(kFile, 999) == -1);
    assert(OpenIndexFile(kFile, file));
    assert(GetFirstFreeNodeIndex(file) == -1);
    assert(ReadNode(file, firstLeaf - 1, parent));
    for (int i = 0; i < static_cast<int>(after.size()); ++i) {
        assert(parent.keys[i] == after[i].back());
        assert(parent.references[i] == firstLeaf + i);
        Node leaf{};
        assert(ReadNode(file, firstLeaf + i, leaf));
        assert(leaf.leafStatus == kLeafNode);
        for (int j = 0; j < kMaxKeys; ++j) {
            if (j < static_cast<int>(after[i].size())) {
                assert(leaf.keys[j] == after[i][j]);
                assert(leaf.references[j] == records.at(after[i][j]));
            } else {
                assert(leaf.keys[j] == -1 && leaf.references[j] == -1);
            }
        }
    }
    for (int i = 1; i < firstLeaf - 1; ++i) {
        Node ancestor{};
        assert(ReadNode(file, i, ancestor));
        assert(ancestor.keys[0] == after.back().back());
        assert(ancestor.references[0] == i + 1);
    }
    CloseIndexFile(file);
    assert(remove(kFile) == 0);
}
} // namespace

int main() {
    // Required insertion: retain 6/180 in the left leaf and move 10 right.
    CheckCase({{2, 3, 5, 7, 10}, {14, 24}}, 6, 180,
              {{2, 3, 5, 6, 7}, {10, 14, 24}}, 0);
    // New smallest key; right sibling has just one available slot.
    CheckCase({{2, 3, 5, 7, 10}, {14, 24, 30, 40}}, 1, 101,
              {{1, 2, 3, 5, 7}, {10, 14, 24, 30, 40}}, 0);
    // The inserted pair itself moves to the left sibling.
    CheckCase({{1, 2}, {5, 7, 10, 14, 24}}, 3, 180,
              {{1, 2, 3}, {5, 7, 10, 14, 24}}, 0);
    // A larger global maximum must propagate through multiple ancestors.
    CheckCase({{1, 2}, {5, 7, 10, 14, 24}}, 30, 180,
              {{1, 2, 5}, {7, 10, 14, 24, 30}}, 1, true);
    // Full left sibling: fall back to the right sibling.
    CheckCase({{1, 2, 3, 4, 5}, {10, 12, 14, 16, 18}, {20, 22}}, 13, 180,
              {{1, 2, 3, 4, 5}, {10, 12, 13, 14, 16}, {18, 20, 22}}, 1);
    // Both have room: deterministically prefer the left sibling.
    CheckCase({{1, 2}, {10, 12, 14, 16, 18}, {20, 22}}, 13, 180,
              {{1, 2, 10}, {12, 13, 14, 16, 18}, {20, 22}}, 1);
    const vector<vector<int>> full{{1, 2, 3, 4, 5}, {10, 12, 14, 16, 18},
                                   {20, 22, 24, 26, 28}};
    CheckCase(full, 13, 180, full, -1);
    // Duplicate rejection must leave every byte unchanged, despite available space.
    const vector<vector<int>> duplicate{{1, 2}, {5, 7, 10, 14, 24}};
    CheckCase(duplicate, 10, 999, duplicate, -1);
    const vector<vector<int>> noSibling{{5, 7, 10, 14, 24}};
    CheckCase(noSibling, 6, 180, noSibling, -1);
    cout << "Member 3 leaf redistribution tests passed\n";
}
