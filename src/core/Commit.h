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
    Commit()
        : commitId(""), parentHash(""), authorName(""), authorEmail(""),
          timestamp(0), message("") {}
    Commit(const std::string& commitId ,const std::string& parentHash ,const std::string& authorName,
       const std::string& authorEmail , std::int64_t timestamp ,const std::string& message);

    const std::string& getCommitId()const;
    const std::string& getParentHash()const;
    const std::string& getAuthorName()const;
    const std::string& getAuthorEmail()const;
    std::int64_t getTimestamp()const;
    const std::string& getMessage()const;
};
#endif