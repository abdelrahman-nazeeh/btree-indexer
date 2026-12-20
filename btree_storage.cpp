#include "btree_storage.h"

#include <algorithm>
#include <array>

using namespace std;

namespace btree {
namespace {

streamoff NodeOffset(int32_t nodeIndex) {
    return static_cast<streamoff>(sizeof(FileHeader)) +
           static_cast<streamoff>(nodeIndex - 1) * sizeof(Node);
}

bool IsValidNodeIndex(int32_t nodeIndex) {
    return nodeIndex >= kRootNodeIndex;
}

void ResetStream(std::fstream& file) {
    file.clear();
}

} // namespace

Node EmptyNode(bool isLeaf) {
    Node node{};
    node.keyCount = 0;
    node.isLeaf = isLeaf ? 1 : 0;
    node.nextLeaf = 0;
    node.nextFree = 0;
    return node;
}

bool CreateIndexFileFile(const string& fileName) {
    fstream file(fileName, ios::in | ios::out | ios::binary | ios::trunc);
    if (!file) {
        return false;
    }

    FileHeader header{};
    header.magic = kFileMagic;
    header.version = kFileVersion;
    header.nodeSize = sizeof(Node);
    header.rootNodeIndex = kRootNodeIndex;
    header.firstFreeNodeIndex = 0;
    // Index 0 is reserved, and index 1 is the root already present on disk.
    header.nodeCount = 2;

    const Node root = EmptyNode(true);
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.write(reinterpret_cast<const char*>(&root), sizeof(root));
    file.flush();
    return static_cast<bool>(file);
}

bool OpenIndexFile(const string& fileName, fstream& file) {
    file.open(fileName, ios::in | ios::out | ios::binary);
    if (!file) {
        return false;
    }

    FileHeader header{};
    if (!ReadFileHeader(file, header) || header.magic != kFileMagic ||
        header.version != kFileVersion || header.nodeSize != sizeof(Node) ||
        header.rootNodeIndex != kRootNodeIndex) {
        CloseIndexFile(file);
        return false;
    }
    return true;
}

void CloseIndexFile(fstream& file) {
    if (file.is_open()) {
        file.flush();
        file.close();
    }
}

bool ReadFileHeader(fstream& file, FileHeader& header) {
    ResetStream(file);
    file.seekg(0, ios::beg);
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    return static_cast<bool>(file);
}

bool WriteFileHeader(fstream& file, const FileHeader& header) {
    ResetStream(file);
    file.seekp(0, ios::beg);
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.flush();
    return static_cast<bool>(file);
}

bool ReadNode(fstream& file, int32_t nodeIndex, Node& node) {
    if (!IsValidNodeIndex(nodeIndex)) {
        return false;
    }
    ResetStream(file);
    file.seekg(NodeOffset(nodeIndex), ios::beg);
    file.read(reinterpret_cast<char*>(&node), sizeof(node));
    return static_cast<bool>(file);
}

bool WriteNode(fstream& file, int32_t nodeIndex, const Node& node) {
    if (!IsValidNodeIndex(nodeIndex)) {
        return false;
    }
    ResetStream(file);
    file.seekp(NodeOffset(nodeIndex), ios::beg);
    file.write(reinterpret_cast<const char*>(&node), sizeof(node));
    file.flush();
    return static_cast<bool>(file);
}

int32_t AllocateNode(fstream& file, bool isLeaf) {
    FileHeader header{};
    if (!ReadFileHeader(file, header)) {
        return 0;
    }

    int32_t nodeIndex = 0;
    if (header.firstFreeNodeIndex != 0) {
        nodeIndex = header.firstFreeNodeIndex;
        Node recycled{};
        if (!ReadNode(file, nodeIndex, recycled)) {
            return 0;
        }
        header.firstFreeNodeIndex = recycled.nextFree;
    } else {
        nodeIndex = header.nodeCount;
        ++header.nodeCount;
    }

    if (!WriteFileHeader(file, header) ||
        !WriteNode(file, nodeIndex, EmptyNode(isLeaf))) {
        return 0;
    }
    return nodeIndex;
}

bool ReleaseNode(fstream& file, int32_t nodeIndex) {
    if (!IsValidNodeIndex(nodeIndex)) {
        return false;
    }

    FileHeader header{};
    if (!ReadFileHeader(file, header) || nodeIndex == header.rootNodeIndex) {
        return false;
    }

    Node freeNode = EmptyNode(true);
    freeNode.nextFree = header.firstFreeNodeIndex;
    if (!WriteNode(file, nodeIndex, freeNode)) {
        return false;
    }

    header.firstFreeNodeIndex = nodeIndex;
    return WriteFileHeader(file, header);
}

} // namespace btree
