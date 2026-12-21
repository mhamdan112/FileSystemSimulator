#ifndef DISK_H
#define DISK_H

#include <array>
#include <string>
#include <vector>

// A virtual disk kept in memory.
class Disk {
public:
    static constexpr int BLOCK_SIZE = 512;
    static constexpr int TOTAL_BLOCKS = 100;

    Disk();

    bool writeBlock(int blockNumber, const std::string& data);
    std::string readBlock(int blockNumber) const;
    bool clearBlock(int blockNumber);

    // "next block" pointer, used by linked allocation (-1 = last block)
    void setNext(int blockNumber, int nextBlock);
    int getNext(int blockNumber) const;

private:
    bool isValid(int blockNumber) const;

    std::vector<std::array<char, BLOCK_SIZE>> blocks;
    std::vector<int> next;
};

#endif
