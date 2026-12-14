#include "Branch.h"



Branch::Branch(
    const std::string& name,
    const std::string& parentBranch,
    const std::string& forkCommitId
):  name(name),
    parentBranch(parentBranch),
    forkCommitId(forkCommitId)
{}

Branch::Branch(const std::string& name)
    : Branch(name,"","")
{}

const std::string& Branch::getName()const{
    return name;
}

const std::string& Branch::getParentBranch()const{
    return parentBranch;
}

const std::string& Branch::getForkCommitId()const{
    return forkCommitId;
}