#ifndef COMMITSERVICE_H
#define COMMITSERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "core/Commit.h"
#include "core/TrackedFile.h"
#include "datastructures/MyArrayList.h"

class CommitService{
private:
    IRepositoryStorage* storage;
    std::string workingAreaPath;

    std::string getCurrentBranch()const;
    std::string getHeadCommitId() const;
    ChangeType determineChangeType(const std::string& path,const MyArrayList<TrackedFile>& headFiles) const;
    MyArrayList<TrackedFile> buildCommitFiles(const std::string& parentHash) const;
    std::string computeCommitId(const std::string& parentHash,
                                const std::string& authorName,
                                const std::string& authorEmail,
                                std::int64_t timestamp,
                                const std::string& message,
                                const MyArrayList<TrackedFile>& files) const;
    void updateWorkingArea(const std::string& commitId);

public:
    explicit CommitService(IRepositoryStorage* storage);

    void add(const std::string& path);
    std::string commit(const std::string& message);
    void revert(const std::string& commitId);
    void reset(const std::string& commitId,const std::string& mode);
};

#endif