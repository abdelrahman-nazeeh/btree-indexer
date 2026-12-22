
#pragma once

#include <cstdint>
#include <fstream>
#include <string>

using namespace std;

namespace btree {

constexpr int kMaxKeys = 5;
constexpr int kNodeIntegerCount = 1 + (kMaxKeys * 2);
constexpr int kFirstNodeIndex = 0;
constexpr int kLeafNode = 0;
constexpr int kInternalNode = 1;
constexpr int kEmptyNode = -1;

// Assignment 2 stores exactly 11 integers per node:
// status, (key, reference), (key, reference), ... five times.
#pragma pack(push, 1)
struct Node {
    int32_t leafStatus;
    int32_t keys[kMaxKeys];
    int32_t references[kMaxKeys];
};
#pragma pack(pop)

static_assert(sizeof(Node) == kNodeIntegerCount * sizeof(int32_t),
              "Assignment node must contain exactly 11 integers");

Node EmptyNode();

// The assignment requires this exact signature. numberOfRecords is the total
// number of node records created, including special Node 0.
void CreateIndexFileFile(string filename, int numberOfRecords);

bool OpenIndexFile(string filename, fstream& file);
void CloseIndexFile(fstream& file);

bool ReadNode(fstream& file, int nodeIndex, Node& node);
bool WriteNode(fstream& file, int nodeIndex, const Node& node);

// Returns the next pre-allocated free node, or -1 when the free list is empty.
// nodeStatus must be kLeafNode or kInternalNode.
int AllocateNode(fstream& file, int nodeStatus = kLeafNode);

// Recycling is not needed for the assignment's insertion-only scope, but it
// preserves the required free-node linked-list representation.
bool ReleaseNode(fstream& file, int nodeIndex);

int GetFirstFreeNodeIndex(fstream& file);

} // namespace btree
