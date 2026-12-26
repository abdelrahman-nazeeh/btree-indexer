#include "btree_ops.h"

#include <algorithm>
#include <iostream>
#include <utility>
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
bool UpdateParentMaxKeys(fstream& file, const vector<int>& path, int childIdx, int newKey) {
    int currentChild = childIdx;

    for (int i = static_cast<int>(path.size()) - 1; i >= 0; --i) {
        int parentIdx = path[i];
        Node parent{};
        if (!ReadNode(file, parentIdx, parent)) {
            return false;
        }

        int keyCount = CountKeys(parent);
        bool updated = false;
        for (int j = 0; j < keyCount; ++j) {
            if (parent.references[j] == currentChild) {
                if (newKey > parent.keys[j]) {
                    parent.keys[j] = newKey;
                    if (!WriteNode(file, parentIdx, parent)) {
                        return false;
                    }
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
    return true;
}

enum class RedistributionStatus { Inserted, NoSpace, IOError };

struct RedistributionResult {
    RedistributionStatus status;
    int nodeIndex;
};

// Overflow lives in memory: never write a sixth pair into a five-pair node.
// Try the immediate left sibling first, then the immediate right sibling.
RedistributionResult RedistributeLeaf(fstream& file, const vector<int>& path,
                                    int leafIndex, const Node& leaf,
                                    int key, int byteOffset) {
    const RedistributionResult noSpace{RedistributionStatus::NoSpace, -1};
    const RedistributionResult ioError{RedistributionStatus::IOError, -1};
    if (path.empty()) {
        return noSpace; // A root leaf has no sibling; Member 4 must split it.
    }

    Node parent{};
    if (!ReadNode(file, path.back(), parent) || parent.leafStatus != kInternalNode) {
        return ioError;
    }
    const int parentCount = CountKeys(parent);
    int leafPosition = -1;
    for (int i = 0; i < parentCount; ++i) {
        if (parent.references[i] == leafIndex) {
            leafPosition = i;
            break;
        }
    }
    if (leafPosition == -1) {
        return ioError;
    }

    for (int direction : {-1, 1}) {
        const int siblingPosition = leafPosition + direction;
        if (siblingPosition < 0 || siblingPosition >= parentCount) {
            continue;
        }
        const int siblingIndex = parent.references[siblingPosition];
        Node sibling{};
        if (!ReadNode(file, siblingIndex, sibling)) {
            return ioError;
        }
        if (sibling.leafStatus != kLeafNode || CountKeys(sibling) == kMaxKeys) {
            continue;
        }

        vector<pair<int, int>> entries;
        for (int i = 0; i < kMaxKeys; ++i) {
            entries.emplace_back(leaf.keys[i], leaf.references[i]);
        }
        entries.emplace_back(key, byteOffset);
        sort(entries.begin(), entries.end());

        // Move only the boundary pair, preserving each key's byte offset.
        const auto moved = direction < 0 ? entries.front() : entries.back();
        if (direction < 0) {
            entries.erase(entries.begin());
        } else {
            entries.pop_back();
        }
        const int siblingCount = CountKeys(sibling);
        int position = siblingCount;
        while (position > 0 && sibling.keys[position - 1] > moved.first) {
            sibling.keys[position] = sibling.keys[position - 1];
            sibling.references[position] = sibling.references[position - 1];
            --position;
        }
        sibling.keys[position] = moved.first;
        sibling.references[position] = moved.second;

        Node updatedLeaf = leaf;
        for (int i = 0; i < kMaxKeys; ++i) {
            updatedLeaf.keys[i] = entries[i].first;
            updatedLeaf.references[i] = entries[i].second;
        }
        // Child node indices stay unchanged; update both associated maxima.
        parent.keys[leafPosition] = updatedLeaf.keys[kMaxKeys - 1];
        parent.keys[siblingPosition] = sibling.keys[siblingCount];
        if (!WriteNode(file, leafIndex, updatedLeaf) ||
            !WriteNode(file, siblingIndex, sibling) ||
            !WriteNode(file, path.back(), parent)) {
            return ioError;
        }
        const vector<int> ancestors(path.begin(), path.end() - 1);
        if (!UpdateParentMaxKeys(file, ancestors, path.back(), parent.keys[parentCount - 1])) {
            return ioError;
        }
        return {RedistributionStatus::Inserted,
                moved.first == key ? siblingIndex : leafIndex};
    }
    return noSpace;
}

using Entry = pair<int, int>;  // (key, reference)

vector<Entry> GetEntries(const Node& node) {
    vector<Entry> entries;
    for (int i = 0; i < CountKeys(node); ++i) {
        entries.emplace_back(node.keys[i], node.references[i]);
    }
    return entries;
}

// Writes entries [from, to) into the node at nodeIdx.
bool SaveNode(fstream& file, int nodeIdx, int status,
              const vector<Entry>& entries, int from, int to) {
    Node node = EmptyNode();
    node.leafStatus = status;
    for (int i = from; i < to; ++i) {
        node.keys[i - from] = entries[i].first;
        node.references[i - from] = entries[i].second;
    }
    return WriteNode(file, nodeIdx, node);
}

// Checks BEFORE writing anything that there are enough free nodes.
bool HasSpaceToSplit(fstream& file, const vector<int>& path) {
    int needed = 0;
    // The leaf (path.size()) is known to be full. Go up while nodes are full.
    for (int level = static_cast<int>(path.size()); level >= 0; --level) {
        if (level < static_cast<int>(path.size())) {
            Node node{};
            if (!ReadNode(file, path[level], node)) return false;
            if (CountKeys(node) < kMaxKeys) break;
        }
        needed += (level == 0) ? 2 : 1;  // level 0 is the root
    }
    int freeIdx = GetFirstFreeNodeIndex(file);
    while (needed > 0 && freeIdx != kEmptyNode) {
        Node node{};
        if (!ReadNode(file, freeIdx, node)) return false;
        freeIdx = node.keys[0];
        --needed;
    }
    return needed == 0;
}

// Splits the full node nodeIdx while adding one entry to it.
// path holds its ancestors (root first).
// Returns the node that received the new entry, or -1 on failure.
int SplitNode(fstream& file, vector<int> path, int nodeIdx, Entry added) {
    Node node{};
    if (!ReadNode(file, nodeIdx, node)) return -1;
    const int status = node.leafStatus;

    vector<Entry> entries = GetEntries(node);  // 5 old entries
    entries.push_back(added);                  // + 1 = 6
    sort(entries.begin(), entries.end());
    const int half = static_cast<int>(entries.size()) / 2;
    const Entry leftMax{entries[half - 1].first, 0};
    const Entry rightMax{entries.back().first, 0};
    const bool goesLeft = added.first <= leftMax.first;

    if (path.empty()) {
        // Root split: both halves move out, node 1 stays the root.
        const int left = AllocateNode(file, status);
        const int right = AllocateNode(file, status);
        if (left == -1 || right == -1) return -1;
        const vector<Entry> rootEntries{{leftMax.first, left},
                                        {rightMax.first, right}};
        if (!SaveNode(file, left, status, entries, 0, half) ||
            !SaveNode(file, right, status, entries, half, 6) ||
            !SaveNode(file, nodeIdx, kInternalNode, rootEntries, 0, 2)) {
            return -1;
        }
        return goesLeft ? left : right;
    }

    // Non-root split: lower half stays, upper half goes to a new node.
    const int right = AllocateNode(file, status);
    if (right == -1 || !SaveNode(file, nodeIdx, status, entries, 0, half) ||
        !SaveNode(file, right, status, entries, half, 6)) {
        return -1;
    }
    const int result = goesLeft ? nodeIdx : right;

    // Fix the parent: the old child's maximum is now smaller...
    const int parentIdx = path.back();
    path.pop_back();
    Node parent{};
    if (!ReadNode(file, parentIdx, parent)) return -1;
    vector<Entry> parentEntries = GetEntries(parent);
    for (Entry& e : parentEntries) {
        if (e.second == nodeIdx) e.first = leftMax.first;
    }
    const int count = static_cast<int>(parentEntries.size());
    if (!SaveNode(file, parentIdx, kInternalNode, parentEntries, 0, count)) {
        return -1;
    }

    // ...and the new node needs its own entry.
    const Entry newEntry{rightMax.first, right};
    if (count == kMaxKeys) {  // parent is full too: split it
        return SplitNode(file, path, parentIdx, newEntry) == -1 ? -1 : result;
    }
    parentEntries.push_back(newEntry);
    sort(parentEntries.begin(), parentEntries.end());
    if (!SaveNode(file, parentIdx, kInternalNode, parentEntries, 0, count + 1) ||
        !UpdateParentMaxKeys(file, path, parentIdx, parentEntries.back().first)) {
        return -1;
    }
    return result;
}

} // namespace

void DisplayIndexFileContent(string filename) {
    fstream file;
    if (!OpenIndexFile(filename, file)) return;

    Node node{};
    for (int i = 0; ReadNode(file, i, node); ++i) {
        cout << node.leafStatus;
        for (int j = 0; j < kMaxKeys; ++j) {
            cout << ' ' << node.keys[j] << ' ' << node.references[j];
        }
        cout << '\n';
    }
    CloseIndexFile(file);
}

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
            if (!UpdateParentMaxKeys(file, path, currentIdx, Key)) {
                CloseIndexFile(file);
                return -1;
            }
        }

        CloseIndexFile(file);
        return currentIdx;
    }

    // Leaf is full (overflow):
    const auto result = RedistributeLeaf(file, path, currentIdx, current, Key, ByteOffset);
    if (result.status == RedistributionStatus::Inserted) {
        CloseIndexFile(file);
        return result.nodeIndex;
    }
    if (result.status == RedistributionStatus::IOError) {
        CloseIndexFile(file);
        return -1;
    }
    // No sibling has space: split.
    int newIdx = -1;
    if (HasSpaceToSplit(file, path)) {
        newIdx = SplitNode(file, path, currentIdx, {Key, ByteOffset});
    }
    CloseIndexFile(file);
    return newIdx;
}

} // namespace btree
