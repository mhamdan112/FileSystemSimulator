
#include "allocation.h"

AllocationInfo AllocationManager::allocate(
    int requiredBlocks,
    Bitmap& bitmap,
    AllocationStrategy strategy
) {
    AllocationInfo info;

    if (requiredBlocks < 0) {
        return info;
    }

    if (requiredBlocks == 0) {
        return info;
    }

    if (strategy == AllocationStrategy::CONTIGUOUS) {
        info.dataBlocks = bitmap.allocateContiguous(requiredBlocks);
    }

    else if (strategy == AllocationStrategy::LINKED) {
        info.dataBlocks = bitmap.allocateAny(requiredBlocks);
    }

    else if (strategy == AllocationStrategy::INDEXED) {

        if (requiredBlocks + 1 > bitmap.getFreeBlocks()) {
            return info;
        }

        std::vector<int> index = bitmap.allocateAny(1);

        if (index.empty()) {
            return info;
        }

        info.indexBlock = index[0];

        info.dataBlocks = bitmap.allocateAny(requiredBlocks);

        if (static_cast<int>(info.dataBlocks.size()) != requiredBlocks) {
            bitmap.releaseBlock(info.indexBlock);

            for (int block : info.dataBlocks) {
                bitmap.releaseBlock(block);
            }

            info.dataBlocks.clear();
            info.indexBlock = -1;
        }
    }

    return info;
}

void AllocationManager::release(
    const AllocationInfo& info,
    Bitmap& bitmap
) {
    for (int block : info.dataBlocks) {
        bitmap.releaseBlock(block);
    }

    if (info.indexBlock != -1) {
        bitmap.releaseBlock(info.indexBlock);
    }
}

std::string AllocationManager::strategyName(
    AllocationStrategy strategy
) {
    switch (strategy) {
        case AllocationStrategy::CONTIGUOUS:
            return "Contiguous";

        case AllocationStrategy::LINKED:
            return "Linked";

        case AllocationStrategy::INDEXED:
            return "Indexed";
    }

    return "Unknown";
}
