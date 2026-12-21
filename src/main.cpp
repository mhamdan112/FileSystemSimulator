#include "compare.h"
#include "filesystem.h"

#include <cstdlib>
#include <iostream>
#include <string>

// prints a question and returns the line typed by the user
std::string ask(const std::string& question) {
    std::cout << question;
    std::string answer;

    if (!std::getline(std::cin, answer)) {
        std::cout << "\nNo more input. Exiting.\n";
        std::exit(0);
    }

    return answer;
}

// returns -1 if the text is not a number
int toNumber(const std::string& text) {
    try {
        return std::stoi(text);
    } catch (...) {
        return -1;
    }
}

void showMenu(const std::string& directory) {
    std::cout << "\n========================================\n"
              << "         FILE SYSTEM SIMULATOR\n"
              << "========================================\n"
              << " 1. Create File          10. Display Bitmap\n"
              << " 2. Write File           11. Disk Statistics\n"
              << " 3. Read File            12. Select Allocation Method\n"
              << " 4. Delete File          13. Change Directory\n"
              << " 5. Rename File          14. Remove Directory\n"
              << " 6. List Files           15. File Info (blocks used)\n"
              << " 7. Create Directory     16. Write Test Data (big file)\n"
              << " 8. List Directories     17. Compare Allocation Methods\n"
              << " 9. Display Disk          0. Exit\n"
              << "========================================\n"
              << "Current directory: " << directory << '\n';
}

void selectMethod(FileSystem& fs) {
    std::cout << "\n1. Contiguous\n2. Linked\n3. Indexed\n";
    int method = toNumber(ask("Choice: "));

    if (method == 1) {
        fs.setAllocationStrategy(AllocationStrategy::CONTIGUOUS);
    } else if (method == 2) {
        fs.setAllocationStrategy(AllocationStrategy::LINKED);
    } else if (method == 3) {
        fs.setAllocationStrategy(AllocationStrategy::INDEXED);
    } else {
        std::cout << "Invalid method.\n";
        return;
    }

    std::cout << "Allocation method updated.\n";
}

int main() {
    FileSystem fs;
    std::string message;

    while (true) {
        showMenu(fs.currentDirectory());
        int choice = toNumber(ask("Enter choice: "));

        switch (choice) {
        case 1:
            fs.createFile(ask("Enter file name: "), message);
            std::cout << message << '\n';
            break;

        case 2: {
            std::string name = ask("Enter file name: ");
            fs.writeFile(name, ask("Enter content: "), message);
            std::cout << message << '\n';
            break;
        }

        case 3: {
            std::string content;

            if (fs.readFile(ask("Enter file name: "), content, message)) {
                std::cout << "\nFile Content:\n" << content << '\n';
            } else {
                std::cout << message << '\n';
            }
            break;
        }

        case 4:
            fs.deleteFile(ask("Enter file name: "), message);
            std::cout << message << '\n';
            break;

        case 5: {
            std::string oldName = ask("Enter old file name: ");
            fs.renameFile(oldName, ask("Enter new file name: "), message);
            std::cout << message << '\n';
            break;
        }

        case 6: {
            auto files = fs.listFiles();

            for (const auto& file : files) {
                std::cout << file << '\n';
            }
            if (files.empty()) {
                std::cout << "No files found.\n";
            }
            break;
        }

        case 7:
            fs.createDirectory(ask("Enter directory name: "), message);
            std::cout << message << '\n';
            break;

        case 8: {
            auto directories = fs.listDirectories();

            for (const auto& directory : directories) {
                std::cout << "[DIR] " << directory << '\n';
            }
            if (directories.empty()) {
                std::cout << "No directories found.\n";
            }
            break;
        }

        case 9:
            fs.displayDisk();
            break;

        case 10:
            fs.displayBitmap();
            break;

        case 11:
            fs.displayStatistics();
            break;

        case 12:
            selectMethod(fs);
            break;

        case 13:
            fs.changeDirectory(ask("Enter path (.. to go back): "), message);
            std::cout << message << '\n';
            break;

        case 14:
            fs.removeDirectory(ask("Enter directory name: "), message);
            std::cout << message << '\n';
            break;

        case 15:
            fs.displayFileInfo(ask("Enter file name: "));
            break;

        case 16: {
            std::string name = ask("Enter file name (must exist): ");
            int count = toNumber(ask("How many blocks (1-100): "));

            if (count < 1 || count > Disk::TOTAL_BLOCKS) {
                std::cout << "Invalid number of blocks.\n";
                break;
            }

            fs.writeFile(name, std::string(count * Disk::BLOCK_SIZE, 'A'),
                         message);
            std::cout << message << '\n';
            break;
        }

        case 17:
            compareAllocationMethods();
            break;

        case 0:
            std::cout << "Exiting File System Simulator.\n";
            return 0;

        default:
            std::cout << "Invalid choice. Try again.\n";
        }
    }
}
