#ifndef IREPOSITORYSTORAGE_H
#define IREPOSITORYSTORAGE_H

#include <string>
#include "core/Repository.h"
#include "core/Commit.h"
#include "core/RefTable.h"
#include "core/StagingArea.h"
#include "core/Config.h"
#include "core/Conflict.h"
#include "core/MergeState.h"
#include "datastructures/BST.h"
#include "datastructures/BranchTree.h"
#include "datastructures/MyArrayList.h"
#include "core/TrackedFile.h"

class IRepositoryStorage{
public:
    virtual ~IRepositoryStorage()=default;

    virtual void init()=0;
    virtual void load()=0;
    virtual void save()=0;

    virtual Config getConfig() const = 0;
    virtual void setConfig(const Config& config) = 0;
    virtual std::string getHead() const = 0;
    virtual void setHead(const std::string& headRef) = 0;

    virtual Commit* findCommit(const std::string& commitId) = 0;
    virtual void addCommit(const Commit& commit) = 0;
    virtual MyArrayList<Commit> getAllCommits() const = 0;
    virtual MyArrayList<std::string> getCommitFiles(const std::string& commitId) const = 0;

    virtual void setBranchRef(const std::string& branchName, const std::string& commitId) = 0;
    virtual bool getBranchRef(const std::string& branchName, std::string& commitId) const = 0;
    virtual bool branchExists(const std::string& branchName) const = 0;
    virtual RefTable* getRefTable() const = 0;
    virtual BranchTree& getBranchTree() = 0;

    virtual StagingArea* getStagingArea() const = 0;
    virtual void saveStaging() = 0;
    virtual void loadStaging() = 0;

    virtual void setMergeState(const MergeState& state) = 0;
    virtual MergeState* getMergeState() const = 0;
    virtual void clearMergeState() = 0;
    virtual void addMergeConflict(const Conflict& conflict) = 0;
    virtual MyArrayList<Conflict> getMergeConflicts() const = 0;
    virtual void clearMergeConflicts() = 0;
    virtual std::string getWorkingAreaPath()const=0;
    virtual MyArrayList<TrackedFile> getCommitTrackedFiles(const std::string& commitId)const=0;

    virtual void saveCommitFiles(const std::string& commitId,const MyArrayList<TrackedFile>& files)=0;
    virtual std::string readCommitFileContent(const std::string& commitId,const std::string& path)const=0;
    virtual void updateMergeConflict(const std::string& filePath, ConflictResolution resolution)=0;

};

#endif