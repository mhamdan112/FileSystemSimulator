
#ifndef BITMAP_H
#define BITMAP_H

#include <vector>

class Bitmap {
public:
    explicit Bitmap(int totalBlocks);

    bool allocateBlock(int blockNumber);
    std::vector<int> allocateAny(int count);
    std::vector<int> allocateContiguous(int count);

    void releaseBlock(int blockNumber);

    // biggest group of free blocks sitting next to each other
    int largestFreeRun() const;

    bool isFree(int blockNumber) const;

    int getFreeBlocks() const;
    int getUsedBlocks() const;
    int getTotalBlocks() const;

    void display() const;

private:
    std::vector<bool> map;
};

#endif
