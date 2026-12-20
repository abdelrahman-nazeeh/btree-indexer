#pragma once
#include <cstdint>
#include <fstream>
#include <string>
using namespace std;

namespace btree {
// The assignment examples use nodes with at most five keys.
constexpr int32_t kMaxKeys = 5;
constexpr int32_t kMaxChildren = kMaxKeys + 1;
constexpr int32_t kRootNodeIndex = 1;

// Node index 0 is reserved as the null/sentinel index.  The first real node
// is always the root at index 1.
#pragma pack(push, 1)
struct Node {
    int32_t keyCount;
    int32_t isLeaf;
    int32_t keys[kMaxKeys];
    int64_t offsets[kMaxKeys];
    int32_t children[kMaxChildren];
    int32_t nextLeaf;
    int32_t nextFree;
};

struct FileHeader {
    uint32_t magic;
    uint32_t version;
    uint32_t nodeSize;
    int32_t rootNodeIndex;
    int32_t firstFreeNodeIndex;
    int32_t nodeCount;
    int32_t reserved[2];
};
#pragma pack(pop)

constexpr std::uint32_t kFileMagic = 0x42545245; // "BTRE"
constexpr std::uint32_t kFileVersion = 1;

static_assert(sizeof(Node) == 100, "Node layout must remain fixed on disk");
static_assert(sizeof(FileHeader) == 32, "FileHeader layout must remain fixed on disk");

Node EmptyNode(bool isLeaf);

// Creates/truncates an index file, writes its header, and creates an empty
// root leaf at Node 1.  The default is useful for the assignment's simple
// tests; integrated code should pass its own filename.
bool CreateIndexFileFile(const string& fileName = "index.dat");

bool OpenIndexFile(const string& fileName, fstream& file);
void CloseIndexFile(fstream& file);

bool ReadFileHeader(fstream& file, FileHeader& header);
bool WriteFileHeader(fstream& file, const FileHeader& header);

// Node indexes are logical indexes, not byte offsets.  Node 1 is the root.
bool ReadNode(fstream& file, int32_t nodeIndex, Node& node);
bool WriteNode(fstream& file, int32_t nodeIndex, const Node& node);

// Returns a free-list node when available; otherwise appends a new node.
int32_t AllocateNode(fstream& file, bool isLeaf = true);

// Adds a node to the free-node linked list.  Deletion is not required by the
// assignment, but this helper completes the allocation contract and is useful
// for future recycling tests.
bool ReleaseNode(fstream& file, int32_t nodeIndex);

} // namespace btree
