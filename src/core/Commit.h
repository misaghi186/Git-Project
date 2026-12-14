#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <cstdint>

class Commit{
private:
    std::string commitId;
    std::string parentHash;
    std::string authorName;
    std::string authorEmail;
    std::int64_t timestamp;
    std::string message;

public:
    Commit(const std::string& commitId ,const std::string& parentHash ,const std::string& authorName,
       const std::string& authorEmail , std::int64_t timestamp ,const std::string& message);

    std::string getCommitId()const;
    std::string getParentHash()const;
    std::string getAuthorName()const;
    std::string getAuthorEmail()const;
    std::int64_t getTimestamp()const;
    std::string getMessage()const;
};
#endif