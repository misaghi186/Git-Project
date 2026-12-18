#ifndef HASHER_H
#define HASHER_H

#include <string>

class Hasher {
private:
    static std::string sha1(const std::string& input);

public:
    static std::string hashBlob(const std::string& content);
    static std::string hashCommit(const std::string& content);
};

#endif