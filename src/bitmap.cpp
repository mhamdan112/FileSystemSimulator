
#include "bitmap.h"
#include <iostream>

Bitmap::Bitmap(int totalBlocks) {
    map.resize(totalBlocks, false);
}

bool Bitmap::allocateBlock(int blockNumber) {
    if (blockNumber < 0 || blockNumber >= getTotalBlocks()) {
        return false;
    }

    if (map[blockNumber]) {
        return false;
    }

    map[blockNumber] = true;
    return true;
}

std::vector<int> Bitmap::allocateAny(int count) {
    std::vector<int> allocated;

    if (count < 0 || count > getFreeBlocks()) {
        return allocated;
    }

    for (int i = 0; i < getTotalBlocks() && count > 0; i++) {
        if (!map[i]) {
            map[i] = true;
            allocated.push_back(i);
            count--;
        }
    }

    return allocated;
}

std::vector<int> Bitmap::allocateContiguous(int count) {
    std::vector<int> allocated;

    if (count < 0) {
        return allocated;
    }

    if (count == 0) {
        return allocated;
    }

    for (int i = 0; i <= getTotalBlocks() - count; i++) {
        bool available = true;

        for (int j = 0; j < count; j++) {
            if (map[i + j]) {
                available = false;
                break;
            }
        }

        if (available) {
            for (int j = 0; j < count; j++) {
                map[i + j] = true;
                allocated.push_back(i + j);
            }

            return allocated;
        }
    }

    return allocated;
}

void Bitmap::releaseBlock(int blockNumber) {
    if (blockNumber >= 0 && blockNumber < getTotalBlocks()) {
        map[blockNumber] = false;
    }
}

bool Bitmap::isFree(int blockNumber) const {
    if (blockNumber < 0 || blockNumber >= getTotalBlocks()) {
        return false;
    }

    return !map[blockNumber];
}

int Bitmap::getFreeBlocks() const {
    int count = 0;

    for (bool used : map) {
        if (!used) {
            count++;
        }
    }

    return count;
}

int Bitmap::getUsedBlocks() const {
    return getTotalBlocks() - getFreeBlocks();
}

int Bitmap::getTotalBlocks() const {
    return static_cast<int>(map.size());
}

void Bitmap::display() const {
    std::cout << "\n========== FREE SPACE BITMAP ==========\n";

    for (int i = 0; i < getTotalBlocks(); i++) {
        std::cout << (map[i] ? "1 " : "0 ");

        if ((i + 1) % 10 == 0) {
            std::cout << '\n';
        }
    }

    std::cout << "\n0 = Free, 1 = Occupied\n";
}

int Bitmap::largestFreeRun() const {
    int best = 0;
    int current = 0;

    for (bool used : map) {
        current = used ? 0 : current + 1;

        if (current > best) {
            best = current;
        }
    }

    return best;
}
