#include "btree_storage.h"

#include <algorithm>

using namespace std;

namespace btree {
namespace {

streamoff NodeOffset(int nodeIndex) {
    return static_cast<streamoff>(nodeIndex) * sizeof(Node);
}

bool IsValidNodeIndex(int nodeIndex) {
    return nodeIndex >= kFirstNodeIndex;
}

bool IsValidNodeStatus(int nodeStatus) {
    return nodeStatus == kLeafNode || nodeStatus == kInternalNode;
}

// True only if the node already exists, so the file can never grow.
bool NodeExists(fstream& file, int nodeIndex) {
    file.clear();
    file.seekg(0, ios::end);
    return IsValidNodeIndex(nodeIndex) && NodeOffset(nodeIndex) < file.tellg();
}

void ResetStream(fstream& file) {
    file.clear();
}

bool ReadRawNode(fstream& file, int nodeIndex, Node& node) {
    int32_t values[kNodeIntegerCount]{};
    file.seekg(NodeOffset(nodeIndex), ios::beg);
    file.read(reinterpret_cast<char*>(values), sizeof(values));
    if (!file) {
        return false;
    }

    node.leafStatus = values[0];
    for (int i = 0; i < kMaxKeys; ++i) {
        node.keys[i] = values[1 + (i * 2)];
        node.references[i] = values[2 + (i * 2)];
    }
    return true;
}

bool WriteRawNode(fstream& file, int nodeIndex, const Node& node) {
    int32_t values[kNodeIntegerCount]{};
    values[0] = node.leafStatus;
    for (int i = 0; i < kMaxKeys; ++i) {
        values[1 + (i * 2)] = node.keys[i];
        values[2 + (i * 2)] = node.references[i];
    }

    file.seekp(NodeOffset(nodeIndex), ios::beg);
    file.write(reinterpret_cast<const char*>(values), sizeof(values));
    file.flush();
    return static_cast<bool>(file);
}

} // namespace

Node EmptyNode() {
    Node node{};
    node.leafStatus = kEmptyNode;
    fill(begin(node.keys), end(node.keys), kEmptyNode);
    fill(begin(node.references), end(node.references), kEmptyNode);
    return node;
}

void CreateIndexFileFile(string filename, int numberOfRecords) {
    if (numberOfRecords <= 0) {
        return;
    }

    fstream file(filename, ios::in | ios::out | ios::binary | ios::trunc);
    if (!file) {
        return;
    }

    // Node 0 is the free-list head. Its second integer is keys[0] while the
    // node is empty.
    Node nodeZero = EmptyNode();
    nodeZero.keys[0] = numberOfRecords > 1 ? 1 : kEmptyNode;
    if (!WriteRawNode(file, 0, nodeZero)) {
        return;
    }

    // Every remaining pre-allocated node is empty. Its second integer points
    // to the next empty node, and the last one points to -1.
    for (int nodeIndex = 1; nodeIndex < numberOfRecords; ++nodeIndex) {
        Node empty = EmptyNode();
        empty.keys[0] =
            nodeIndex + 1 < numberOfRecords ? nodeIndex + 1 : kEmptyNode;
        if (!WriteRawNode(file, nodeIndex, empty)) {
            return;
        }
    }

    file.flush();
}

bool OpenIndexFile(string filename, fstream& file) {
    file.open(filename, ios::in | ios::out | ios::binary);
    return static_cast<bool>(file);
}

void CloseIndexFile(fstream& file) {
    if (file.is_open()) {
        file.flush();
        file.close();
    }
}

bool ReadNode(fstream& file, int nodeIndex, Node& node) {
    if (!IsValidNodeIndex(nodeIndex)) {
        return false;
    }

    ResetStream(file);
    file.seekg(NodeOffset(nodeIndex), ios::beg);
    return ReadRawNode(file, nodeIndex, node);
}

bool WriteNode(fstream& file, int nodeIndex, const Node& node) {
    if (!NodeExists(file, nodeIndex)) {
        return false;
    }

    ResetStream(file);
    file.seekp(NodeOffset(nodeIndex), ios::beg);
    return WriteRawNode(file, nodeIndex, node);
}

int GetFirstFreeNodeIndex(fstream& file) {
    Node nodeZero{};
    if (!ReadNode(file, kFirstNodeIndex, nodeZero) ||
        nodeZero.leafStatus != kEmptyNode) {
        return kEmptyNode;
    }
    return nodeZero.keys[0];
}

int AllocateNode(fstream& file, int nodeStatus) {
    if (!IsValidNodeStatus(nodeStatus)) {
        return kEmptyNode;
    }

    Node nodeZero{};
    if (!ReadNode(file, kFirstNodeIndex, nodeZero) ||
        nodeZero.leafStatus != kEmptyNode) {
        return kEmptyNode;
    }

    const int nodeIndex = nodeZero.keys[0];
    if (nodeIndex < 1) {
        return kEmptyNode;
    }

    Node freeNode{};
    if (!ReadNode(file, nodeIndex, freeNode) ||
        freeNode.leafStatus != kEmptyNode) {
        return kEmptyNode;
    }

    nodeZero.keys[0] = freeNode.keys[0];
    Node allocated = EmptyNode();
    allocated.leafStatus = nodeStatus;

    if (!WriteNode(file, kFirstNodeIndex, nodeZero) ||
        !WriteNode(file, nodeIndex, allocated)) {
        return kEmptyNode;
    }
    return nodeIndex;
}

bool ReleaseNode(fstream& file, int nodeIndex) {
    if (nodeIndex <= kFirstNodeIndex) {
        return false;
    }

    Node nodeZero{};
    if (!ReadNode(file, kFirstNodeIndex, nodeZero) ||
        nodeZero.leafStatus != kEmptyNode) {
        return false;
    }

    Node released = EmptyNode();
    released.keys[0] = nodeZero.keys[0];
    nodeZero.keys[0] = nodeIndex;
    return WriteNode(file, nodeIndex, released) &&
           WriteNode(file, kFirstNodeIndex, nodeZero);
}

} // namespace btree
