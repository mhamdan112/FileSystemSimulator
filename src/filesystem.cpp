#include "filesystem.h"

#include <iostream>
#include <sstream>

FileSystem::FileSystem()
    : bitmap(Disk::TOTAL_BLOCKS),
      currentStrategy(AllocationStrategy::CONTIGUOUS),
      cwd("/") {
}

// turns any path into a clean full path (handles "." and "..")
std::string FileSystem::fullPath(const std::string& path) const {
    std::string joined = path;

    if (path.empty() || path[0] != '/') {
        joined = cwd + "/" + path;
    }

    std::vector<std::string> parts;
    std::stringstream stream(joined);
    std::string part;

    while (std::getline(stream, part, '/')) {
        if (part == "..") {
            if (!parts.empty()) {
                parts.pop_back();
            }
        } else if (!part.empty() && part != ".") {
            parts.push_back(part);
        }
    }

    std::string result;

    for (const auto& p : parts) {
        result += "/" + p;
    }

    return result.empty() ? "/" : result;
}

// ---------------- files ----------------

bool FileSystem::createFile(const std::string& path, std::string& message) {
    if (path.empty() || path.back() == '/') {
        message = "Invalid file name.";
        return false;
    }

    std::string full = fullPath(path);

    if (files.count(full) || directories.exists(full)) {
        message = "A file or directory with this name already exists.";
        return false;
    }

    if (!directories.exists(DirectoryManager::parentOf(full))) {
        message = "Parent directory does not exist.";
        return false;
    }

    FileEntry entry;
    entry.strategy = currentStrategy;
    files[full] = entry;

    message = "File created successfully.";
    return true;
}

bool FileSystem::writeFile(const std::string& path, const std::string& content,
                           std::string& message) {
    auto it = files.find(fullPath(path));

    if (it == files.end()) {
        message = "File does not exist.";
        return false;
    }

    int size = static_cast<int>(content.size());
    int required = (size + Disk::BLOCK_SIZE - 1) / Disk::BLOCK_SIZE;

    // Free the old blocks first so that overwriting a file can reuse them.
    AllocationInfo old = it->second.allocation;
    AllocationManager::release(old, bitmap);

    AllocationInfo info =
        AllocationManager::allocate(required, bitmap, currentStrategy);

    if (static_cast<int>(info.dataBlocks.size()) != required) {
        // no space, so take the old blocks back and keep the old data
        for (int block : old.dataBlocks) {
            bitmap.allocateBlock(block);
        }
        bitmap.allocateBlock(old.indexBlock);

        if (currentStrategy == AllocationStrategy::CONTIGUOUS &&
            bitmap.getFreeBlocks() >= required) {
            message = "Write failed: enough free blocks, but not next to "
                      "each other (external fragmentation).";
        } else {
            message = "Write failed: not enough disk space.";
        }
        return false;
    }

    for (int block : old.dataBlocks) {
        disk.clearBlock(block);
    }
    disk.clearBlock(old.indexBlock);

    for (int i = 0; i < required; i++) {
        disk.writeBlock(info.dataBlocks[i],
                        content.substr(i * Disk::BLOCK_SIZE, Disk::BLOCK_SIZE));
    }

    // linked: every block points to the next one
    if (currentStrategy == AllocationStrategy::LINKED) {
        for (int i = 0; i + 1 < required; i++) {
            disk.setNext(info.dataBlocks[i], info.dataBlocks[i + 1]);
        }
    }

    // indexed: one extra block holds the list of data blocks
    if (info.indexBlock != -1) {
        std::string list;

        for (int block : info.dataBlocks) {
            list += std::to_string(block) + " ";
        }
        disk.writeBlock(info.indexBlock, list);
    }

    it->second.allocation = info;
    it->second.strategy = currentStrategy;
    it->second.size = size;

    message = "File written successfully.";
    return true;
}

std::vector<int> FileSystem::findBlocks(const FileEntry& entry) const {
    std::vector<int> blocks;
    const AllocationInfo& info = entry.allocation;

    if (info.dataBlocks.empty()) {
        return blocks;
    }

    int first = info.dataBlocks.front();

    if (entry.strategy == AllocationStrategy::CONTIGUOUS) {
        // only the start block and the length are needed
        int count = static_cast<int>(info.dataBlocks.size());

        for (int i = 0; i < count; i++) {
            blocks.push_back(first + i);
        }
    } else if (entry.strategy == AllocationStrategy::LINKED) {
        // follow the chain from the first block
        for (int b = first; b != -1; b = disk.getNext(b)) {
            blocks.push_back(b);
        }
    } else {
        // read the numbers stored in the index block
        std::stringstream list(disk.readBlock(info.indexBlock));
        int block;

        while (list >> block) {
            blocks.push_back(block);
        }
    }

    return blocks;
}

bool FileSystem::readFile(const std::string& path, std::string& content,
                          std::string& message) const {
    auto it = files.find(fullPath(path));

    if (it == files.end()) {
        message = "File does not exist.";
        return false;
    }

    content.clear();

    for (int block : findBlocks(it->second)) {
        content += disk.readBlock(block);
    }

    content.resize(it->second.size);   // cut the unused end of the last block

    message = "File read successfully.";
    return true;
}

void FileSystem::freeBlocks(const AllocationInfo& info) {
    for (int block : info.dataBlocks) {
        disk.clearBlock(block);
    }
    disk.clearBlock(info.indexBlock);
    AllocationManager::release(info, bitmap);
}

bool FileSystem::deleteFile(const std::string& path, std::string& message) {
    auto it = files.find(fullPath(path));

    if (it == files.end()) {
        message = "File does not exist.";
        return false;
    }

    freeBlocks(it->second.allocation);
    files.erase(it);

    message = "File deleted successfully.";
    return true;
}

bool FileSystem::renameFile(const std::string& oldPath,
                            const std::string& newName,
                            std::string& message) {
    auto it = files.find(fullPath(oldPath));

    if (it == files.end()) {
        message = "Original file does not exist.";
        return false;
    }

    if (newName.empty() || newName == "." || newName == ".." ||
        newName.find('/') != std::string::npos) {
        message = "Invalid new file name.";
        return false;
    }

    std::string parent = DirectoryManager::parentOf(it->first);
    std::string target = (parent == "/" ? "" : parent) + "/" + newName;

    if (files.count(target) || directories.exists(target)) {
        message = "New name already exists.";
        return false;
    }

    FileEntry entry = it->second;
    files.erase(it);
    files[target] = entry;

    message = "File renamed successfully.";
    return true;
}

// ---------------- directories ----------------

bool FileSystem::createDirectory(const std::string& path,
                                 std::string& message) {
    std::string full = fullPath(path);

    if (path.empty() || files.count(full) ||
        !directories.createDirectory(full)) {
        message = "Directory creation failed (name taken or parent missing).";
        return false;
    }

    message = "Directory created successfully.";
    return true;
}

bool FileSystem::removeDirectory(const std::string& path,
                                 std::string& message) {
    std::string full = fullPath(path);

    if (full == cwd) {
        message = "Cannot remove the current directory.";
        return false;
    }

    if (!listFiles(full).empty() || !directories.removeDirectory(full)) {
        message = "Cannot remove: directory is missing, not empty, or root.";
        return false;
    }

    message = "Directory removed successfully.";
    return true;
}

bool FileSystem::changeDirectory(const std::string& path,
                                 std::string& message) {
    std::string full = fullPath(path);

    if (!directories.exists(full)) {
        message = "Directory does not exist.";
        return false;
    }

    cwd = full;
    message = "Now in " + cwd;
    return true;
}

std::string FileSystem::currentDirectory() const {
    return cwd;
}

std::vector<std::string> FileSystem::listFiles(const std::string& path) const {
    std::string directory = fullPath(path);
    std::vector<std::string> result;

    for (const auto& file : files) {
        if (DirectoryManager::parentOf(file.first) == directory) {
            result.push_back(DirectoryManager::nameOf(file.first));
        }
    }

    return result;
}

std::vector<std::string> FileSystem::listDirectories(
    const std::string& path
) const {
    return directories.listDirectories(fullPath(path));
}

// ---------------- display ----------------

void FileSystem::setAllocationStrategy(AllocationStrategy strategy) {
    currentStrategy = strategy;
}

AllocationStrategy FileSystem::getAllocationStrategy() const {
    return currentStrategy;
}

bool FileSystem::getFileInfo(const std::string& path, FileInfo& info) const {
    auto it = files.find(fullPath(path));

    if (it == files.end()) {
        return false;
    }

    info.size = it->second.size;
    info.strategy = it->second.strategy;
    info.dataBlocks = findBlocks(it->second);
    info.indexBlock = it->second.allocation.indexBlock;
    return true;
}

std::vector<BlockOwner> FileSystem::getBlockMap() const {
    std::vector<BlockOwner> map(Disk::TOTAL_BLOCKS);

    for (const auto& file : files) {
        for (int block : file.second.allocation.dataBlocks) {
            map[block].path = file.first;
        }

        int index = file.second.allocation.indexBlock;

        if (index != -1) {
            map[index].path = file.first;
            map[index].isIndexBlock = true;
        }
    }

    return map;
}

void FileSystem::displayFileInfo(const std::string& path) const {
    auto it = files.find(fullPath(path));

    if (it == files.end()) {
        std::cout << "File does not exist.\n";
        return;
    }

    const FileEntry& entry = it->second;

    std::cout << "\nPath       : " << it->first << '\n';
    std::cout << "Size       : " << entry.size << " bytes\n";
    std::cout << "Allocation : "
              << AllocationManager::strategyName(entry.strategy) << '\n';

    if (entry.allocation.indexBlock != -1) {
        std::cout << "Index block: " << entry.allocation.indexBlock << '\n';
    }

    std::cout << "Data blocks: ";
    std::string separator =
        entry.strategy == AllocationStrategy::LINKED ? " -> " : " ";
    std::vector<int> blocks = findBlocks(entry);

    for (std::size_t i = 0; i < blocks.size(); i++) {
        std::cout << (i ? separator : "") << blocks[i];
    }
    std::cout << (blocks.empty() ? "none" : "") << '\n';
}

void FileSystem::displayDisk() const {
    std::cout << "\n========== VIRTUAL DISK ==========\n";

    for (int i = 0; i < Disk::TOTAL_BLOCKS; i++) {
        std::cout << "[" << i << ":" << (bitmap.isFree(i) ? "FREE" : "USED")
                  << "] ";

        if ((i + 1) % 5 == 0) {
            std::cout << '\n';
        }
    }
}

void FileSystem::displayBitmap() const {
    bitmap.display();
}

void FileSystem::displayStatistics() const {
    int total = bitmap.getTotalBlocks();
    int used = bitmap.getUsedBlocks();

    std::cout << "\n========== DISK STATISTICS ==========\n";
    std::cout << "Total Blocks     : " << total << '\n';
    std::cout << "Used Blocks      : " << used << '\n';
    std::cout << "Free Blocks      : " << bitmap.getFreeBlocks() << '\n';
    std::cout << "Largest Free Run : " << bitmap.largestFreeRun() << '\n';
    std::cout << "Block Size       : " << Disk::BLOCK_SIZE << " bytes\n";
    std::cout << "Total Storage    : " << total * Disk::BLOCK_SIZE << " bytes\n";
    std::cout << "Utilization      : " << used * 100.0 / total << "%\n";
    std::cout << "Allocation       : "
              << AllocationManager::strategyName(currentStrategy) << '\n';
}

int FileSystem::getUsedBlocks() const { return bitmap.getUsedBlocks(); }
int FileSystem::getFreeBlocks() const { return bitmap.getFreeBlocks(); }
int FileSystem::getLargestFreeRun() const { return bitmap.largestFreeRun(); }
