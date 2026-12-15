#include "Commit.h"

Commit::Commit(
    const std::string& commitId,
    const std::string& parentHash,
    const std::string& authorName,
    const std::string& authorEmail,
    std::int64_t timestamp,
    const std::string& message
)
    : commitId(commitId),
      parentHash(parentHash),
      authorName(authorName),
      authorEmail(authorEmail),
      timestamp(timestamp),
      message(message)
{}

const std::string& Commit::getCommitId()const{
    return commitId;
}

const std::string& Commit::getParentHash() const {
    return parentHash;
}

const std::string& Commit::getAuthorName() const {
    return authorName;
}

const std::string& Commit::getAuthorEmail() const {
    return authorEmail;
}

std::int64_t Commit::getTimestamp() const {
    return timestamp;
}

const std::string& Commit::getMessage() const {
    return message;
}