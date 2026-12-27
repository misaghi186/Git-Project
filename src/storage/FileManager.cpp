#include "FileManager.h"

#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <iterator>

std::string FileManager::readFile(const std::string& path){
    std::ifstream file(path,std::ios::binary);

    if(!file.is_open()){
        throw std::runtime_error("File not open"+path);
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
        throw std::runtime_error("File not open" +path);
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

void FileManager::deleteFile(const std::string& path) {
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (ec) throw std::runtime_error("File deletion failed: " + ec.message());
}

void FileManager::copyFile(const std::string& source, const std::string& destination){
    std::error_code ec;
    std::filesystem::copy_file(
        source, destination,
        std::filesystem::copy_options::overwrite_existing, ec
    );
    if (ec) throw std::runtime_error("File copy failed: " + ec.message());
}

void FileManager::appendToFile(const std::string& path , const std::string& content){
    std::ofstream file(path, std::ios::binary | std::ios::app);
    if(!file.is_open())throw std::runtime_error("File not open for append");
    file.write(content.data(),content.size());
    if(!file)throw std::runtime_error("File apped failed");
}


void FileManager::removeDirectory(const std::string& path) {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
    if (ec) throw std::runtime_error("Directory removal failed: " + ec.message());
}

void FileManager::moveFile(const std::string& source, const std::string& destination){
    std::error_code ec;
    std::filesystem::rename(source,destination,ec);
    if(ec)throw std::runtime_error("File move failed: "+ ec.message());
}

MyArrayList<std::string> FileManager::listDirectory(const std::string& path){
    MyArrayList<std::string> result;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(path, ec)) {
        result.add(entry.path().filename().string());
    }
    if (ec) throw std::runtime_error("Directory listing failed: " + ec.message());
    return result;
}


MyArrayList<std::string> FileManager::listFilesRecursive(const std::string& path) {
    MyArrayList<std::string> result;
    std::error_code ec;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(path, ec)) {
        if (entry.is_regular_file()) {
            result.add(entry.path().string());
        }
    }
    if (ec) throw std::runtime_error("Recursive listing failed: " + ec.message() + " path:[" + path + "]");
    return result;
}

void FileManager::copyDirectory(const std::string& source,const std::string& destination){
    std::error_code ec;
    std::filesystem::copy(source, destination,
        std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing, ec);
    if (ec) throw std::runtime_error("Directory copy failed: " + ec.message());
}