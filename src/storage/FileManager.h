#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include "datastructures/MyArrayList.h"

class FileManager {
public:
    static std::string readFile(const std::string& path);
    static void writeFile(const std::string& path, const std::string& content);
    static void appendToFile(const std::string& path, const std::string& content);
    static bool fileExists(const std::string& path);
    static bool directoryExists(const std::string& path);
    static void createDirectory(const std::string& path);
    static void removeDirectory(const std::string& path);
    static void deleteFile(const std::string& path);
    static void copyFile(const std::string& source, const std::string& destination);
    static void moveFile(const std::string& source, const std::string& destination);
    static MyArrayList<std::string> listDirectory(const std::string& path);
    static MyArrayList<std::string> listFilesRecursive(const std::string& path);
    static void copyDirectory(const std::string& source, const std::string& destination);
};

#endif