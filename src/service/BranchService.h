#ifndef BRANCHSERVICE_H
#define BRANCHSERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "datastructures/MyArrayList.h"

class BranchService{
private:
    IRepositoryStorage* storage;
    std::string workingAreaPath;

    std::string getCurrentBranch()const;
    std::string getHeadCommitId()const;
    void updateWorkingArea(const std::string& commitId);


public:
    explicit BranchService(IRepositoryStorage* storage);

    void branch();
    void branch(const std::string& branchName);
    void checkout(const std::string& name);
    void search(const std::string& keyword);
};


#endif