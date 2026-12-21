
#ifndef ALLOCATION_H
#define ALLOCATION_H

#include "bitmap.h"
#include <vector>
#include <string>

enum class AllocationStrategy {
    CONTIGUOUS,
    LINKED,
    INDEXED
};

struct AllocationInfo {
    std::vector<int> dataBlocks;
    int indexBlock = -1;
};

class AllocationManager {
public:
    static AllocationInfo allocate(
        int requiredBlocks,
        Bitmap& bitmap,
        AllocationStrategy strategy
    );

    static void release(
        const AllocationInfo& info,
        Bitmap& bitmap
    );

    static std::string strategyName(
        AllocationStrategy strategy
    );
};

#endif
