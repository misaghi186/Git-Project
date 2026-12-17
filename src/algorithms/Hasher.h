#ifndef HASHER_H
#define HASHER_H

#include <string>


class Hasher{
public:
    static std::string hashBlob(const std::string& content);
    static std::string hashCommit(const std::string& content);
};

#endif
