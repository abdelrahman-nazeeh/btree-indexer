#include <iostream>
#include <limits>

#include "btree_ops.h"

// Keeps asking until the user types a number that is 0 or more.
int readNumber(const char* prompt) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= 0) return value;
        if (std::cin.eof()) return 0;  // input closed: 0 exits the menu
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter a number that is 0 or more.\n";
    }
}

int main() {
    const char* file = "index.bin";
    bool created = false;

    while (true) {
        std::cout << "\n1) Create new index file\n2) Insert\n3) Search\n"
                     "4) Display\n0) Exit\n";
        const int choice = readNumber("Choice: ");

        if (choice == 0) break;
        if (choice == 1) {
            const int n = readNumber("Number of nodes: ");
            if (n < 2) {
                std::cout << "You need at least 2 nodes.\n";
                continue;
            }
            CreateIndexFileFile(file, n);
            created = true;
            std::cout << "File created.\n";
        } else if (choice < 2 || choice > 4) {
            std::cout << "Unknown choice.\n";
        } else if (!created) {
            std::cout << "Create the file first (choice 1).\n";
        } else if (choice == 2) {
            const int key = readNumber("Key: ");
            const int offset = readNumber("Byte offset: ");
            const int node = InsertNewRecordAtIndex(file, key, offset);
            if (node == -1) {
                std::cout << "Not inserted (duplicate key or no space).\n";
            } else {
                std::cout << "Inserted in node " << node << ".\n";
            }
        } else if (choice == 3) {
            const int offset = SearchARecord(file, readNumber("Key: "));
            if (offset == -1) {
                std::cout << "Not found.\n";
            } else {
                std::cout << "Byte offset: " << offset << '\n';
            }
        } else {
            DisplayIndexFileContent(file);
        }
    }
}
