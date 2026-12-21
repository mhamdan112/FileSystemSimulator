#include "disk.h"

#include <algorithm>
#include <cstring>

Disk::Disk() : blocks(TOTAL_BLOCKS), next(TOTAL_BLOCKS, -1) {
    for (auto& block : blocks) {
        block.fill('\0');
    }
}

bool Disk::isValid(int blockNumber) const {
    return blockNumber >= 0 && blockNumber < TOTAL_BLOCKS;
}

bool Disk::writeBlock(int blockNumber, const std::string& data) {
    if (!isValid(blockNumber)) {
        return false;
    }

    blocks[blockNumber].fill('\0');

    int length = std::min(static_cast<int>(data.size()), BLOCK_SIZE);
    std::memcpy(blocks[blockNumber].data(), data.data(), length);

    return true;
}

std::string Disk::readBlock(int blockNumber) const {
    if (!isValid(blockNumber)) {
        return "";
    }

    return std::string(blocks[blockNumber].data(), BLOCK_SIZE);
}

bool Disk::clearBlock(int blockNumber) {
    if (!isValid(blockNumber)) {
        return false;
    }

    blocks[blockNumber].fill('\0');
    next[blockNumber] = -1;
    return true;
}

void Disk::setNext(int blockNumber, int nextBlock) {
    if (isValid(blockNumber)) {
        next[blockNumber] = nextBlock;
    }
}

int Disk::getNext(int blockNumber) const {
    return isValid(blockNumber) ? next[blockNumber] : -1;
}
