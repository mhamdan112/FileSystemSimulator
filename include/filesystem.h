#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <map>
#include <string>
#include <vector>

#include "allocation.h"
#include "bitmap.h"
#include "directory.h"
#include "disk.h"

struct FileEntry {
    int size = 0;
    AllocationStrategy strategy = AllocationStrategy::CONTIGUOUS;
    AllocationInfo allocation;
};

// Used by the GUI to look inside the file system.
struct FileInfo {
    int size = 0;
    AllocationStrategy strategy = AllocationStrategy::CONTIGUOUS;
    std::vector<int> dataBlocks;   // in file order (found the real way)
    int indexBlock = -1;
};

// Who is using a block? An empty path means the block is free.
struct BlockOwner {
    std::string path;
    bool isIndexBlock = false;
};

// All "path" arguments can be absolute (/docs/a.txt) or relative (a.txt).
// Functions that can fail return false and put the reason in "message".
class FileSystem {
public:
    FileSystem();

    bool createFile(const std::string& path, std::string& message);
    bool writeFile(const std::string& path, const std::string& content,
                   std::string& message);
    bool readFile(const std::string& path, std::string& content,
                  std::string& message) const;
    bool deleteFile(const std::string& path, std::string& message);
    bool renameFile(const std::string& oldPath, const std::string& newName,
                    std::string& message);

    bool createDirectory(const std::string& path, std::string& message);
    bool removeDirectory(const std::string& path, std::string& message);
    bool changeDirectory(const std::string& path, std::string& message);
    std::string currentDirectory() const;

    // names only, for the given directory ("." = current one)
    std::vector<std::string> listFiles(const std::string& path = ".") const;
    std::vector<std::string> listDirectories(const std::string& path = ".") const;

    void setAllocationStrategy(AllocationStrategy strategy);
    AllocationStrategy getAllocationStrategy() const;

    bool getFileInfo(const std::string& path, FileInfo& info) const;
    std::vector<BlockOwner> getBlockMap() const;
    std::string fullPath(const std::string& path) const;

    void displayFileInfo(const std::string& path) const;
    void displayDisk() const;
    void displayBitmap() const;
    void displayStatistics() const;

    int getUsedBlocks() const;
    int getFreeBlocks() const;
    int getLargestFreeRun() const;

private:
    Disk disk;
    Bitmap bitmap;
    DirectoryManager directories;
    std::map<std::string, FileEntry> files;   // key = full path

    AllocationStrategy currentStrategy;
    std::string cwd;

    // finds a file's data blocks the way its allocation method would
    std::vector<int> findBlocks(const FileEntry& entry) const;

    void freeBlocks(const AllocationInfo& info);
};

#endif
