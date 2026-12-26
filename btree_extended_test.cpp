#include "btree_ops.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <vector>

using namespace std;
using namespace btree;

int main() {
    constexpr const char* testFile = "member_extended_test.idx";
    const vector<pair<int, int>> records{
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72},
        {19, 84}, {30, 96}, {15, 108}, {1, 120}, {5, 132},
        {2, 144}, {8, 156}, {9, 168}, {6, 180}, {4, 192},
        {11, 204}, {12, 216}, {13, 228}, {17, 240}, {18, 252},
        {16, 264}, {0, 276}
    };

    CreateIndexFileFile(testFile, 10);

    assert(SearchARecord(testFile, 0) == -1);
    assert(SearchARecord(testFile, 999) == -1);

    for (const auto& record : records) {
        assert(InsertNewRecordAtIndex(testFile, record.first, record.second) != -1);
    }

    for (const auto& record : records) {
        assert(SearchARecord(testFile, record.first) == record.second);
    }

    assert(SearchARecord(testFile, -1) == -1);
    assert(SearchARecord(testFile, 31) == -1);
    assert(SearchARecord(testFile, 999) == -1);

    for (const auto& record : records) {
        assert(InsertNewRecordAtIndex(testFile, record.first, 9999) == -1);
    }

    assert(SearchARecord(testFile, 0) == 276);
    assert(SearchARecord(testFile, 30) == 96);

    remove(testFile);
    cout << "Extended assignment test passed\n";
    return 0;
}
