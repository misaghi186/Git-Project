#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include "IRepositoryStorage.h"
#include "HashMapRefTable.h"
#include "AVLStagingArea.h"

class RepositoryStorage : public IRepositoryStorage {
private:
    Repository repository;
    BST<std::string, Commit> commitTree;
    BranchTree branchTree;
    RefTable* refTable;          
    StagingArea* stagingArea;    
    MyArrayList<Conflict> mergeConflicts;
    Config config;
    MergeState* mergeState;     
    std::string headRef;         

    
    std::string myGitPath() const;
    std::string commitsPath() const;
    std::string refsPath() const;
    std::string stagingPath() const;
    std::string headFilePath() const;
    std::string configFilePath() const;
    std::string mergeStateFilePath() const;
    std::string mergeConflictsFilePath() const;
    

    void writeCommitToDisk(const Commit& commit);
    Commit readCommitFromDisk(const std::string& commitId);
    void writeCommitFilesToDisk(const std::string& commitId, const MyArrayList<TrackedFile>& files);
    MyArrayList<TrackedFile> readCommitFilesFromDisk(const std::string& commitId)const;
    void writeRefToDisk(const std::string& branchName, const std::string& commitId,
                        const std::string& parentBranch, const std::string& forkCommitId);
    void readRefFromDisk(const std::string& branchName, std::string& commitId,
                         std::string& parentBranch, std::string& forkCommitId);
    void writeHeadToDisk();
    void readHeadFromDisk();
    void writeConfigToDisk();
    void readConfigFromDisk();
    void writeStagingToDisk();
    void readStagingFromDisk();
    void writeMergeStateToDisk();
    void readMergeStateFromDisk();
    void writeMergeConflictsToDisk();
    void readMergeConflictsFromDisk();

public:
    RepositoryStorage(const std::string& workingAreaPath);
    ~RepositoryStorage() override;

        
    RepositoryStorage(const RepositoryStorage&) = delete;
    RepositoryStorage& operator=(const RepositoryStorage&) = delete;

    void init() override;
    void load() override;
    void save() override;

    Config getConfig() const override;
    void setConfig(const Config& config) override;
    std::string getHead() const override;
    void setHead(const std::string& headRef) override;

    Commit* findCommit(const std::string& commitId) override;
    void addCommit(const Commit& commit) override;
    MyArrayList<Commit> getAllCommits() const override;
    MyArrayList<std::string> getCommitFiles(const std::string& commitId) const override;

    void setBranchRef(const std::string& branchName, const std::string& commitId) override;
    bool getBranchRef(const std::string& branchName, std::string& commitId) const override;
    bool branchExists(const std::string& branchName) const override;
    RefTable* getRefTable() const override;
    BranchTree& getBranchTree() override;

    StagingArea* getStagingArea() const override;
    void saveStaging() override;
    void loadStaging() override;

    void setMergeState(const MergeState& state) override;
    MergeState* getMergeState() const override;
    void clearMergeState() override;
    void addMergeConflict(const Conflict& conflict) override;
    MyArrayList<Conflict> getMergeConflicts() const override;
    void clearMergeConflicts() override;

    std::string getWorkingAreaPath()const override;
    MyArrayList<TrackedFile> getCommitTrackedFiles(const std::string& commitId)const override;

    void saveCommitFiles(const std::string& commitId, const MyArrayList<TrackedFile>& files)override;
    std::string readCommitFileContent(const std::string& commitId,const std::string& path)const override;
    void updateMergeConflict(const std::string& filePath,ConflictResolution resolution)override;

};

#endif