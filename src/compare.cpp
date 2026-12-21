#include "compare.h"
#include "filesystem.h"

#include <iomanip>
#include <iostream>
#include <string>

std::vector<CompareRow> runComparison() {
    const AllocationStrategy strategies[] = {
        AllocationStrategy::CONTIGUOUS,
        AllocationStrategy::LINKED,
        AllocationStrategy::INDEXED
    };

    std::vector<CompareRow> rows;

    for (AllocationStrategy strategy : strategies) {
        FileSystem fs;
        fs.setAllocationStrategy(strategy);
        std::string message;

        for (int i = 0; i < 10; i++) {
            std::string name = "f" + std::to_string(i);
            fs.createFile(name, message);
            fs.writeFile(name, std::string(9 * Disk::BLOCK_SIZE, 'x'), message);
        }

        for (int i = 1; i < 10; i += 2) {
            fs.deleteFile("f" + std::to_string(i), message);
        }

        CompareRow row;
        row.strategy = strategy;
        row.freeBefore = fs.getFreeBlocks();
        row.largestRun = fs.getLargestFreeRun();

        fs.createFile("big", message);
        row.stored = fs.writeFile(
            "big", std::string(25 * Disk::BLOCK_SIZE, 'y'), message);

        // theoretical disk reads needed to get block number 25 of the file
        if (row.stored) {
            if (strategy == AllocationStrategy::CONTIGUOUS) {
                row.reads = 1;
            } else if (strategy == AllocationStrategy::LINKED) {
                row.reads = 25;
            } else {
                row.reads = 2;
            }
        }

        rows.push_back(row);
    }

    return rows;
}

void compareAllocationMethods() {
    std::cout << "\nWorkload: create 10 files of 9 blocks, delete every second "
                 "one,\nthen write one file of 25 blocks.\n\n";

    std::cout << std::left << std::setw(13) << "Method"
              << std::setw(13) << "Free before"
              << std::setw(13) << "Largest run"
              << std::setw(11) << "Big file"
              << "Reads to reach last block\n";

    for (const CompareRow& row : runComparison()) {
        std::cout << std::setw(13) << AllocationManager::strategyName(row.strategy)
                  << std::setw(13) << row.freeBefore
                  << std::setw(13) << row.largestRun
                  << std::setw(11) << (row.stored ? "Stored" : "Failed")
                  << (row.stored ? std::to_string(row.reads) : "-") << '\n';
    }

    std::cout << std::right;
}
