#pragma once

#include "btree_storage.h"

namespace btree {

// Searches for RecordID in the index file.
// Returns the byte offset if found, or -1 if not found.
int SearchARecord(string filename, int RecordID);

// Inserts a new (Key, ByteOffset) pair into the index file.
// Returns the node index where the key was inserted, or -1 on failure/duplicate/full.
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);

} // namespace btree
