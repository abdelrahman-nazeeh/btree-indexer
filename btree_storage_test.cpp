#include "btree_storage.h"

#include <cassert>
#include <cstdio>
#include <iostream>

using namespace std;

int main() {
    constexpr const char* testFile = "member1_storage_test.idx";
    assert(btree::CreateIndexFileFile(testFile));

    fstream file;
    assert(btree::OpenIndexFile(testFile, file));

    btree::FileHeader header{};
    assert(btree::ReadFileHeader(file, header));
    assert(header.rootNodeIndex == btree::kRootNodeIndex);
    assert(header.firstFreeNodeIndex == 0);
    assert(header.nodeCount == 2);

    btree::Node root{};
    assert(btree::ReadNode(file, btree::kRootNodeIndex, root));
    assert(root.isLeaf == 1 && root.keyCount == 0);

    const int32_t node2 = btree::AllocateNode(file, true);
    const int32_t node3 = btree::AllocateNode(file, false);
    assert(node2 == 2 && node3 == 3);

    btree::Node internal{};
    assert(btree::ReadNode(file, node3, internal));
    assert(internal.isLeaf == 0 && internal.keyCount == 0);

    assert(btree::ReleaseNode(file, node2));
    const int32_t reused = btree::AllocateNode(file, true);
    assert(reused == node2);

    btree::CloseIndexFile(file);
    std::remove(testFile);
    std::cout << "Member 1 storage tests passed\n";
}
