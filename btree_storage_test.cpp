#include "btree_storage.h"

#include <cassert>
#include <cstdio>
#include <iostream>

using namespace std;

int main() {
    constexpr const char* testFile = "member1_storage_test.idx";
    constexpr int totalNodes = 10;

    btree::CreateIndexFileFile(testFile, totalNodes);

    ifstream rawFile(testFile, ios::binary);
    int32_t rawNodeZero[btree::kNodeIntegerCount]{};
    assert(rawFile.read(reinterpret_cast<char*>(rawNodeZero), sizeof(rawNodeZero)));
    assert(rawNodeZero[0] == btree::kEmptyNode);
    assert(rawNodeZero[1] == 1);
    for (int i = 2; i < btree::kNodeIntegerCount; ++i) {
        assert(rawNodeZero[i] == btree::kEmptyNode);
    }
    rawFile.close();

    fstream file;
    assert(btree::OpenIndexFile(testFile, file));

    file.seekg(0, ios::end);
    assert(file.tellg() == static_cast<streamoff>(totalNodes * sizeof(btree::Node)));

    btree::Node nodeZero{};
    assert(btree::ReadNode(file, 0, nodeZero));
    assert(nodeZero.leafStatus == btree::kEmptyNode);
    assert(nodeZero.keys[0] == 1);

    btree::Node lastEmpty{};
    assert(btree::ReadNode(file, totalNodes - 1, lastEmpty));
    assert(lastEmpty.leafStatus == btree::kEmptyNode);
    assert(lastEmpty.keys[0] == btree::kEmptyNode);

    for (int expected = 1; expected < totalNodes; ++expected) {
        assert(btree::AllocateNode(file, btree::kLeafNode) == expected);
    }
    assert(btree::AllocateNode(file, btree::kLeafNode) == btree::kEmptyNode);

    btree::Node allocated{};
    assert(btree::ReadNode(file, 1, allocated));
    assert(allocated.leafStatus == btree::kLeafNode);
    for (int i = 0; i < btree::kMaxKeys; ++i) {
        assert(allocated.keys[i] == btree::kEmptyNode);
        assert(allocated.references[i] == btree::kEmptyNode);
    }

    assert(btree::ReleaseNode(file, 3));
    assert(btree::AllocateNode(file, btree::kInternalNode) == 3);

    btree::CloseIndexFile(file);
    remove(testFile);
    cout << "Assignment-compatible storage tests passed\n";
}
