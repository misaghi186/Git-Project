#include "MergeState.h"

MergeState::MergeState(
    const std::string& sourceBranch,
    const std::string& targetBranch,
    const std::string& baseCommitId,
    MergeStatus status
):  sourceBranch(sourceBranch),
    targetBranch(targetBranch),
    baseCommitId(baseCommitId),
    status(status)
{}

const std::string& MergeState::getSourceBranch()const{
    return sourceBranch;
}

const std::string& MergeState::getTargetBranch()const{
    return targetBranch;
}

const std::string& MergeState::getBaseCommitId()const{
    return baseCommitId;
}

MergeStatus MergeState::getStatus()const{
    return status;
}

void MergeState::setStatus(MergeStatus status){
    this->status = status;
}