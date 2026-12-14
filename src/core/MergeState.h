#ifndef MERGESTATE_H
#define MERGESTATE_H

#include <string>

enum class MergeStatus{
    IN_PROGRESS,
    CONFLICTED,
    READY_TO_COMMIT,
    COMPLETED
};

class MergeState{
private:
    std::string sourceBranch;
    std::string targetBranch;
    std::string baseCommitId;
    MergeStatus status;
public:
    MergeState(const std::string& sourceBranch , const std::string& targetBranch , 
       const std::string& baseCommitId , MergeStatus status );

    const std::string& getSourceBranch()const;
    const std::string& getTargetBranch()const;
    const std::string& getBaseCommitId()const;
    MergeStatus getStatus()const;

    void setStatus(MergeStatus status);
};

#endif