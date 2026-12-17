#include "FileManager.h"

#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <iterator>

std::string FileManager::readFile(const std::string& path){
    std::ifstream file(path,std::ios::binary);

    if(!file.is_open()){
        throw std::runtime_error("File not open");
    }
    
    std::string text(
    (std::istreambuf_iterator<char>(file)),
    std::istreambuf_iterator<char>()
    );

    return text;
}

void FileManager::writeFile(const std::string& path, const std::string& content){
    std::ofstream file(path,std::ios::binary | std::ios::trunc);

    if(!file.is_open()){
        throw std::runtime_error("File not open");
    }

    file.write(content.data(),content.size());

    if(!file){
        throw std::runtime_error("File write failed");
    }

}

bool FileManager::fileExists(const std::string& path){
    return std::filesystem::is_regular_file(path);
}

bool FileManager::directoryExists(const std::string& path){
    return std::filesystem::is_directory(path);
}

void FileManager::createDirectory(const std::string& path){
    if(!std::filesystem::create_directories(path) && !directoryExists(path)){
        throw std::runtime_error("Directory creation failed");
    }
}

void FileManager::deleteFile(const std::string& path){
    if(!std::filesystem::remove(path)){
        throw std::runtime_error("File deletion failed");
    }
}

void FileManager::copyFile(const std::string& source, const std::string& destination){
    if(!std::filesystem::copy_file(source,destination)){
        throw std::runtime_error("File copy failed");
    }
}