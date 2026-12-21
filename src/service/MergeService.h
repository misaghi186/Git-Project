#ifndef MERGESERVICE_H
#define MERGESERVICE_H

#include <string>
#include "CommitService.h"
#include "storage/IRepositoryStorage.h"
#include "core/Conflict.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyHashMap.h"
#include "algorithms/DiffEngine.h"
#include "algorithms/Hasher.h"
#include "storage/FileManager.h"

class MergeService{
private:
    IRepositoryStorage* storage;
    std::string workingAreaPath;

    std::string getCurrentBranch()const;
    std::string getHeadCommitId()const;
    std::string findLCA(const std::string& targetCommitId,const std::string& sourceCommitId)const;
    MyArrayList<std::string> getChangedFiles(const std::string& commitId,
        const std::string& baseCommitId)const;


public:
    explicit MergeService(IRepositoryStorage* storage);

    void merge(const std::string& sourceBranch);
    void resolve(const std::string& filePath,ConflictResolution resolution);
};

#endif