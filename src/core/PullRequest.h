#ifndef PULLREQUEST_H
#define PULLREQUEST_H

#include <string>

enum class PullRequestStatus{
    OPEN,
    REJECTED,
    MERGED
};

class PullRequest{
private:
    int id;
    std::string title;
    std::string sourceBranch;
    std::string targetBranch;
    PullRequestStatus status;
public:
    PullRequest(int id , const std::string& title,
        const std::string& sourceBranch, const std::string& targetBranch);

    int getId()const;
    const std::string& getTitle()const;
    const std::string& getSourceBranch()const;
    const std::string& getTargetBranch()const;
    PullRequestStatus getStatus()const;

    void setStatus(PullRequestStatus status);
};

#endif