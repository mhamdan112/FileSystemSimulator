#include "directory.h"

#include <algorithm>

DirectoryManager::DirectoryManager() {
    directories["/"] = {};
}

bool DirectoryManager::exists(const std::string& path) const {
    return directories.count(path) > 0;
}

std::string DirectoryManager::parentOf(const std::string& path) {
    std::size_t slash = path.find_last_of('/');
    return slash == 0 ? "/" : path.substr(0, slash);
}

std::string DirectoryManager::nameOf(const std::string& path) {
    return path.substr(path.find_last_of('/') + 1);
}

bool DirectoryManager::createDirectory(const std::string& path) {
    if (exists(path) || !exists(parentOf(path))) {
        return false;
    }

    directories[path] = {};
    directories[parentOf(path)].push_back(nameOf(path));
    return true;
}

bool DirectoryManager::removeDirectory(const std::string& path) {
    // root can't be removed, and sub-directories must be removed first
    if (path == "/" || !exists(path) || !directories[path].empty()) {
        return false;
    }

    std::vector<std::string>& siblings = directories[parentOf(path)];
    siblings.erase(std::find(siblings.begin(), siblings.end(), nameOf(path)));
    directories.erase(path);
    return true;
}

std::vector<std::string> DirectoryManager::listDirectories(
    const std::string& path
) const {
    auto it = directories.find(path);

    if (it == directories.end()) {
        return {};
    }

    return it->second;
}
