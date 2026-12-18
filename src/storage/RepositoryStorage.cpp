#include "RepositoryStorage.h"
#include "FileManager.h"

#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <filesystem>

std::string RepositoryStorage::repositoryPath;



void RepositoryStorage::initializeRepository(const std::string& rootPath){
    repositoryPath = rootPath + "/.mygit";

    FileManager::createDirectory(repositoryPath);
    FileManager::createDirectory(repositoryPath + "/staging");
    FileManager::createDirectory(repositoryPath + "/refs/heads");
    FileManager::createDirectory(repositoryPath + "/commits");

    FileManager::writeFile(
        repositoryPath + "/HEAD",
        "ref: refs/heads/main\n"
    );

    FileManager::writeFile(
        repositoryPath + "/config",
        "\"\" \"\" \"\"\n"
    );

    FileManager::writeFile(
        repositoryPath + "/MERGE_STATE",
        ""
    );

}

void RepositoryStorage::saveHEAD(const std::string& content){
    FileManager::writeFile(repositoryPath + "/HEAD", content);
}

std::string RepositoryStorage::loadHEAD(){
    return FileManager::readFile(repositoryPath + "/HEAD");
}

void RepositoryStorage::saveConfig(const Config& config){
    std::ostringstream content;

    content << std::quoted(config.getUserName()) << " "
            << std::quoted(config.getUserEmail()) << " "
            << std::quoted(config.getRemoteUrl());

    FileManager::writeFile(repositoryPath + "/config", content.str());
}

Config RepositoryStorage::loadConfig(){
    std::string content = FileManager::readFile(repositoryPath + "/config");

    std::istringstream input(content);

    std::string userName;
    std::string userEmail;
    std::string remoteUrl;

    input >> std::quoted(userName)
          >> std::quoted(userEmail)
          >> std::quoted(remoteUrl);

    if(input.fail()){
        throw std::runtime_error("Invalid config file");
    }

    return Config(userName, userEmail, remoteUrl);
}

void RepositoryStorage::saveCommit(const Commit& commit){
    std::string commitPath=
        repositoryPath + "/commits/" + commit.getCommitId();

    FileManager::createDirectory(commitPath);


     std::ostringstream content;

    content << std::quoted(commit.getCommitId()) << "\n"
            << std::quoted(commit.getParentHash()) << "\n"
            << std::quoted(commit.getAuthorName()) << "\n"
            << std::quoted(commit.getAuthorEmail()) << "\n"
            << commit.getTimestamp() << "\n"
            << std::quoted(commit.getMessage());

    FileManager::writeFile(
        commitPath + "/metadata",
        content.str()
    );
}

Commit RepositoryStorage::loadCommit(const std::string& commitId){
    std::string path =
        repositoryPath + "/commits/" + commitId + "/metadata";

    std::string content = FileManager::readFile(path);

    std::istringstream input(content);

    std::string id;
    std::string parentHash;
    std::string authorName;
    std::string authorEmail;
    std::string message;

    std::int64_t timestamp;

    input >> std::quoted(id)
          >> std::quoted(parentHash)
          >> std::quoted(authorName)
          >> std::quoted(authorEmail)
          >> timestamp
          >> std::quoted(message);

    if(input.fail()){
        throw std::runtime_error("Invalid commit metadata");
    }

    return Commit(
        id,
        parentHash,
        authorName,
        authorEmail,
        timestamp,
        message
    );
}

void RepositoryStorage::saveBranch(const Branch& branch){
    std::string branchName = branch.getName();

    std::string path =
        repositoryPath + "/refs/heads/" + branchName;

    std::string parentDirectory =
        repositoryPath + "/refs/heads";

    std::size_t slash = branchName.find_last_of('/');

    if(slash != std::string::npos){
        parentDirectory += "/" + branchName.substr(0, slash);
    }

    FileManager::createDirectory(parentDirectory);

    std::ostringstream content;

    content << std::quoted(branch.getName()) << "\n"
            << std::quoted(branch.getParentBranch()) << "\n"
            << std::quoted(branch.getForkCommitId());

    FileManager::writeFile(path, content.str());
}

Branch RepositoryStorage::loadBranch(const std::string& branchName){
    std::string path =
        repositoryPath + "/refs/heads/" + branchName;

    std::string content = FileManager::readFile(path);

    std::istringstream input(content);

    std::string name;
    std::string parentBranch;
    std::string forkCommitId;

    input >> std::quoted(name)
          >> std::quoted(parentBranch)
          >> std::quoted(forkCommitId);

    if(input.fail()){
        throw std::runtime_error("Invalid branch file");
    }

    return Branch(name, parentBranch, forkCommitId);
}

void RepositoryStorage::saveMergeState(const MergeState& state){
    std::ostringstream content;

    content << std::quoted(state.getSourceBranch()) << "\n"
            << std::quoted(state.getTargetBranch()) << "\n"
            << std::quoted(state.getBaseCommitId()) << "\n"
            << static_cast<int>(state.getStatus());

    FileManager::writeFile(
        repositoryPath + "/MERGE_STATE",
        content.str()
    );
}

MergeState RepositoryStorage::loadMergeState(){
    std::string content = FileManager::readFile(
        repositoryPath + "/MERGE_STATE"
    );

    std::istringstream input(content);

    std::string sourceBranch;
    std::string targetBranch;
    std::string baseCommitId;

    int status;

    input >> std::quoted(sourceBranch)
          >> std::quoted(targetBranch)
          >> std::quoted(baseCommitId)
          >> status;

    if(input.fail() || status < 0 || status > 3){
        throw std::runtime_error("Invalid merge state");
    }

    return MergeState(
        sourceBranch,
        targetBranch,
        baseCommitId,
        static_cast<MergeStatus>(status)
    );
}