#ifndef COMPARE_H
#define COMPARE_H

#include <vector>

#include "allocation.h"

// Result of the test workload for one allocation method.
struct CompareRow {
    AllocationStrategy strategy;
    int freeBefore = 0;     // free blocks before the big file is written
    int largestRun = 0;     // biggest group of free blocks side by side
    bool stored = false;    // could the 25 block file be stored?
    int reads = 0;          // disk reads to reach its last block (0 if not stored)
};

// Runs: 10 files of 9 blocks, delete every second one, write a 25 block file.
std::vector<CompareRow> runComparison();

// Same thing, printed as a table (used by the text menu).
void compareAllocationMethods();

#endif
