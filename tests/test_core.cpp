#include "filesystem.h"

#include <iostream>
#include <string>

int failed = 0;

#define CHECK(condition)                                              \
    if (!(condition)) {                                               \
        std::cout << "FAIL line " << __LINE__ << ": " #condition "\n"; \
        failed++;                                                     \
    }

void testFiles() {
    FileSystem fs;
    std::string msg, content;

    CHECK(fs.createFile("test.txt", msg));
    CHECK(!fs.createFile("test.txt", msg));
    CHECK(fs.writeFile("test.txt", "Hello Operating Systems!", msg));
    CHECK(fs.readFile("test.txt", content, msg));
    CHECK(content == "Hello Operating Systems!");
    CHECK(fs.renameFile("test.txt", "new.txt", msg));
    CHECK(fs.readFile("new.txt", content, msg));
    CHECK(fs.deleteFile("new.txt", msg));
    CHECK(!fs.readFile("new.txt", content, msg));
    CHECK(fs.getUsedBlocks() == 0);
}

// a file bigger than one block must come back unchanged with every method
void testAllMethods() {
    std::string data = std::string(512, 'a') + std::string(512, 'b') + "end";
    const AllocationStrategy all[] = {AllocationStrategy::CONTIGUOUS,
                                      AllocationStrategy::LINKED,
                                      AllocationStrategy::INDEXED};

    for (AllocationStrategy strategy : all) {
        FileSystem fs;
        std::string msg, content;
        fs.setAllocationStrategy(strategy);

        CHECK(fs.createFile("big", msg));
        CHECK(fs.writeFile("big", data, msg));
        CHECK(fs.readFile("big", content, msg));
        CHECK(content == data);

        int expected = strategy == AllocationStrategy::INDEXED ? 4 : 3;
        CHECK(fs.getUsedBlocks() == expected);

        CHECK(fs.deleteFile("big", msg));
        CHECK(fs.getUsedBlocks() == 0);
    }
}

void testDirectories() {
    FileSystem fs;
    std::string msg;

    CHECK(fs.createDirectory("docs", msg));
    CHECK(!fs.createDirectory("docs", msg));
    CHECK(!fs.createDirectory("missing/child", msg));
    CHECK(fs.changeDirectory("docs", msg));
    CHECK(fs.createFile("a.txt", msg));
    CHECK(fs.changeDirectory("..", msg));
    CHECK(fs.listFiles().empty());
    CHECK(fs.listFiles("docs").size() == 1);
    CHECK(!fs.removeDirectory("docs", msg));      // not empty
    CHECK(fs.deleteFile("/docs/a.txt", msg));
    CHECK(fs.removeDirectory("docs", msg));
}

void testLimits() {
    FileSystem fs;
    std::string msg, content;
    std::string full(Disk::TOTAL_BLOCKS * Disk::BLOCK_SIZE, 'x');

    CHECK(fs.createFile("a", msg));
    CHECK(fs.writeFile("a", full, msg));
    CHECK(fs.writeFile("a", full, msg));          // overwrite on a full disk
    CHECK(!fs.writeFile("a", full + "y", msg));   // too big
    CHECK(fs.readFile("a", content, msg));
    CHECK(content == full);                       // old data is still there
    CHECK(fs.writeFile("a", "", msg));
    CHECK(fs.getUsedBlocks() == 0);
}

void testFragmentation() {
    FileSystem fs;
    std::string msg;
    std::string forty(40 * Disk::BLOCK_SIZE, 'x');

    fs.createFile("a", msg);
    fs.createFile("b", msg);
    fs.createFile("c", msg);
    CHECK(fs.writeFile("a", forty, msg));
    CHECK(fs.writeFile("b", forty, msg));
    CHECK(fs.deleteFile("a", msg));               // holes of 40 and 20

    std::string fifty(50 * Disk::BLOCK_SIZE, 'y');
    CHECK(!fs.writeFile("c", fifty, msg));        // contiguous can't fit it

    fs.setAllocationStrategy(AllocationStrategy::LINKED);
    CHECK(fs.writeFile("c", fifty, msg));         // linked can
}

int main() {
    testFiles();
    testAllMethods();
    testDirectories();
    testLimits();
    testFragmentation();

    if (failed > 0) {
        std::cout << failed << " check(s) failed.\n";
        return 1;
    }

    std::cout << "All tests passed successfully!\n";
    return 0;
}
