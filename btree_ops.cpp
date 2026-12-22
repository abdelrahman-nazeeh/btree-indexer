#include "btree_ops.h"

#include <vector>

using namespace std;

namespace btree {
namespace {

constexpr int kRootNodeIndex = 1;

// Counts active keys in a node (unused slots hold kEmptyNode == -1).
int CountKeys(const Node& node) {
    int count = 0;
    while (count < kMaxKeys && node.keys[count] != kEmptyNode) {
        ++count;
    }
    return count;
}

// Updates ancestor max-key entries if a newly inserted key became the largest key in its subtree.
void UpdateParentMaxKeys(fstream& file, const vector<int>& path, int childIdx, int newKey) {
    int currentChild = childIdx;

    for (int i = static_cast<int>(path.size()) - 1; i >= 0; --i) {
        int parentIdx = path[i];
        Node parent{};
        if (!ReadNode(file, parentIdx, parent)) {
            return;
        }

        int keyCount = CountKeys(parent);
        bool updated = false;
        for (int j = 0; j < keyCount; ++j) {
            if (parent.references[j] == currentChild) {
                if (newKey > parent.keys[j]) {
                    parent.keys[j] = newKey;
                    WriteNode(file, parentIdx, parent);
                    updated = true;
                }
                break;
            }
        }

        if (!updated) {
            break;
        }
        currentChild = parentIdx;
    }
}

} // namespace

int SearchARecord(string filename, int RecordID) {
    fstream file;
    if (!OpenIndexFile(filename, file)) {
        return -1;
    }

    int currentIdx = kRootNodeIndex;
    Node current{};

    while (currentIdx != kEmptyNode) {
        if (!ReadNode(file, currentIdx, current) || current.leafStatus == kEmptyNode) {
            CloseIndexFile(file);
            return -1;
        }

        int keyCount = CountKeys(current);

        if (current.leafStatus == kLeafNode) {
            for (int i = 0; i < keyCount; ++i) {
                if (current.keys[i] == RecordID) {
                    int offset = current.references[i];
                    CloseIndexFile(file);
                    return offset;
                }
            }
            CloseIndexFile(file);
            return -1;
        }

        // Internal node: find the first key >= RecordID and follow its child.
        int nextChild = kEmptyNode;
        for (int i = 0; i < keyCount; ++i) {
            if (RecordID <= current.keys[i]) {
                nextChild = current.references[i];
                break;
            }
        }

        currentIdx = nextChild;
    }

    CloseIndexFile(file);
    return -1;
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset) {
    fstream file;
    if (!OpenIndexFile(filename, file)) {
        return -1;
    }

    Node root{};
    if (!ReadNode(file, kRootNodeIndex, root)) {
        CloseIndexFile(file);
        return -1;
    }

    // If the tree is empty, allocate Node 1 as the root leaf first.
    if (root.leafStatus == kEmptyNode) {
        int allocated = AllocateNode(file, kLeafNode);
        if (allocated != kRootNodeIndex || !ReadNode(file, kRootNodeIndex, root)) {
            CloseIndexFile(file);
            return -1;
        }
    }

    int currentIdx = kRootNodeIndex;
    Node current = root;
    vector<int> path;

    // Traverse from root to the target leaf, recording visited node indices.
    while (current.leafStatus != kLeafNode) {
        if (current.leafStatus != kInternalNode) {
            CloseIndexFile(file);
            return -1;
        }

        path.push_back(currentIdx);
        int keyCount = CountKeys(current);

        int childPos = -1;
        for (int i = 0; i < keyCount; ++i) {
            if (Key <= current.keys[i]) {
                childPos = i;
                break;
            }
        }

        // If Key is larger than all keys in this internal node, go to the rightmost child.
        if (childPos == -1) {
            childPos = keyCount - 1;
        }

        if (childPos < 0 || current.references[childPos] == kEmptyNode) {
            CloseIndexFile(file);
            return -1;
        }

        currentIdx = current.references[childPos];
        if (!ReadNode(file, currentIdx, current)) {
            CloseIndexFile(file);
            return -1;
        }
    }

    int keyCount = CountKeys(current);

    // Reject duplicate keys.
    for (int i = 0; i < keyCount; ++i) {
        if (current.keys[i] == Key) {
            CloseIndexFile(file);
            return -1;
        }
    }

    // Normal insertion: leaf has space.
    if (keyCount < kMaxKeys) {
        int pos = keyCount;
        while (pos > 0 && current.keys[pos - 1] > Key) {
            current.keys[pos] = current.keys[pos - 1];
            current.references[pos] = current.references[pos - 1];
            --pos;
        }

        current.keys[pos] = Key;
        current.references[pos] = ByteOffset;

        if (!WriteNode(file, currentIdx, current)) {
            CloseIndexFile(file);
            return -1;
        }

        if (!path.empty() && pos == keyCount) {
            UpdateParentMaxKeys(file, path, currentIdx, Key);
        }

        CloseIndexFile(file);
        return currentIdx;
    }

    // Leaf is full (overflow):
    // TODO (Member 3): Call redistribution helper using `file`, `path`, `currentIdx`, `Key`, `ByteOffset`.
    // TODO (Member 4): If redistribution cannot resolve overflow, call split helper.
    CloseIndexFile(file);
    return -1;
}

} // namespace btree
