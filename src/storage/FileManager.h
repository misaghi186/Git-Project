#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>

class FileManager{
public:
    static std::string readFile(const std::string& path);
    static void writeFile(const std::string& path , const std::string& content);
    static bool fileExists(const std::string& path);
    static bool directoryExists(const std::string& path);
    static void createDirectory(const std::string& path);
    static void deleteFile(const std::string& path);
    static void copyFile(const std::string& source , const std::string& destination);
};

#endif