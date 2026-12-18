#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include <string>
#include "core/Commit.h"
#include "core/Branch.h"
#include "core/StagingArea.h"
#include "core/MergeState.h"
#include "core/Config.h"

class RepositoryStorage{
private:
    static std::string repositoryPath;
public:
    static void initializeRepository(const std::string& rootPath);

    static void saveHEAD(const std::string& content);
    static std::string loadHEAD();

    static void saveConfig(const Config& config);
    static Config loadConfig();

    static void saveCommit(const Commit& commit);
    static Commit loadCommit(const std::string& commitId);

    static void saveBranch(const Branch& branch);
    static Branch loadBranch(const std::string& branchName);

    static void saveStaging(const StagingArea& staging);
    static StagingArea loadStaging();

    static void saveMergeState(const MergeState& state);
    static MergeState loadMergeState();
};

#endif
