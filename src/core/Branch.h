#ifndef BRANCH_H
#define BRANCH_H

#include <string>

class Branch{
private:
    std::string name;
    std::string parentBranch;
    std::string forkCommitId;
public:
    Branch(const std::string& name);
    Branch(const std::string& name , const std::string& parentBranch , const std::string& forkCommitId);

    const std::string& getName()const;
    const std::string& getParentBranch()const;
    const std::string& getForkCommitId()const;

};

#endif