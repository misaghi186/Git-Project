#include "PullRequest.h"

PullRequest::PullRequest(
    int id,
    const std::string& title,
    const std::string& sourceBranch,
    const std::string& targetBranch
):  id(id),
    title(title),
    sourceBranch(sourceBranch),
    targetBranch(targetBranch),
    status(PullRequestStatus::OPEN)
{}

int PullRequest::getId()const{
    return id;
}

const std::string& PullRequest::getTitle()const{
    return title;
}

const std::string& PullRequest::getSourceBranch()const{
    return sourceBranch;
}

const std::string& PullRequest::getTargetBranch()const{
    return targetBranch;
}

PullRequestStatus PullRequest::getStatus()const{
    return status;
}

void PullRequest::setStatus(PullRequestStatus status){
    this->status = status;
}