#ifndef REMOTESERVICE_H
#define REMOTESERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "storage/FileManager.h"
#include "datastructures/MyArrayList.h"

class RemoteService{
private:
    IRepositoryStorage* storage;
    std::string workingAreaPath;

    std::string getCurrentBranch()const;
    std::string getHeadCommitId() const;
    std::string getRemoteCommitId(const std::string& branchName)const;
    bool isAncestor(const std::string& ancestorId, const std::string& descendantId,const std::string& commitsBasePath)const;
    void copyCommitToRemote(const std::string& commitId,const std::string& remoteGitPath);
    void copyCommitToLocal(const std::string& commitId,const std::string& remoteGitPath);
    void updateWorkingArea(const std::string& commitId);

public:
    explicit RemoteService(IRepositoryStorage* storage);

    void remote(const std::string& url);
    void remote();
    void push();
    void pull();
    void clone(const std::string& remoteUrl);
};

#endif