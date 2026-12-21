#ifndef DIRECTORY_H
#define DIRECTORY_H

#include <map>
#include <string>
#include <vector>

// Keeps the directory tree. Every directory is stored by its full path.
class DirectoryManager {
public:
    DirectoryManager();

    bool createDirectory(const std::string& path);
    bool removeDirectory(const std::string& path);

    bool exists(const std::string& path) const;

    // names of the sub-directories directly inside "path"
    std::vector<std::string> listDirectories(const std::string& path) const;

    // "/a/b" -> parent "/a", name "b"
    static std::string parentOf(const std::string& path);
    static std::string nameOf(const std::string& path);

private:
    std::map<std::string, std::vector<std::string>> directories;
};

#endif
