#include "Commit.h"

Commit::Commit(
    const std::string& commitId,
    const std::string& parentHash,
    const std::string& authorName,
    const std::string& authorEmail,
    std::int64_t timestamp,
    const std::string& message
){
  this->commitId = commitId;
  this->parentHash = parentHash;
  
  this->authorName = authorName;
  this->authorEmail = authorEmail;

  this->timestamp = timestamp;
  this->message = message;
}

std::string Commit::getCommitId()const{
    return commitId;
}

std::string Commit::getParentHash() const {
    return parentHash;
}

std::string Commit::getAuthorName() const {
    return authorName;
}

std::string Commit::getAuthorEmail() const {
    return authorEmail;
}

std::int64_t Commit::getTimestamp() const {
    return timestamp;
}

std::string Commit::getMessage() const {
    return message;
}