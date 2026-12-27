#ifndef WORKSPACESERVICE_H
#define WORKSPACESERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/FileTree.h"
#include "core/StagingArea.h"

class WorkspaceService{
private:
    IRepositoryStorage* storage;
    std::string workingAreaPath;

    MyArrayList<std::string> getWorkingAreaFiles()const;
    MyArrayList<std::string> getHeadFiles()const;
    MyArrayList<StagedChange> getStagedChanges()const;
    std::string getCurrentBranch()const;
    std::string getHeadCommitId()const;

public:
    explicit WorkspaceService(IRepositoryStorage* storage);

    struct StatusResult{
        MyArrayList<std::string> stagedAdded;
        MyArrayList<std::string> stagedModified;
        MyArrayList<std::string> stagedDeleted;
        MyArrayList<std::string> modifiedNotStaged;
        MyArrayList<std::string> deletedNotStaged;
        MyArrayList<std::string> untracked;
    };

    StatusResult status()const;

    MyArrayList<std::string> lsFiles()const;
    void fileTree();
    void fileTree(const std::string& path);
};

#endif