#include "CommitService.h"
#include "storage/FileManager.h"
#include "algorithms/Hasher.h"
#include "core/StagingArea.h"
#include <stdexcept>
#include <memory>
#include <ctime>
#include <iostream>


CommitService::CommitService(IRepositoryStorage* storage)
    :storage(storage),workingAreaPath(storage->getWorkingAreaPath()){
        if (!workingAreaPath.empty() && workingAreaPath.back() == '/') {
        workingAreaPath.pop_back();
    }
}

std::string CommitService::getCurrentBranch()const{
    std::string head = storage->getHead();
    const std::string prefix = "ref: refs/heads/";
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        return head.substr(prefix.size());
    }
    return "";
}

std::string CommitService::getHeadCommitId()const{
    std::string branch = getCurrentBranch();
      if (!branch.empty()) {
        std::string commitId;
        if (storage->getBranchRef(branch, commitId)) return commitId;
        return "";
    }
    return storage->getHead();
}

ChangeType CommitService::determineChangeType(const std::string& path, const MyArrayList<TrackedFile>& headFiles)const{
    std::string absPath = workingAreaPath + "/" + path;
    bool inWorking = FileManager::fileExists(absPath);

    bool inHead = false;
    std::string headHash;
    for(int i=0;i< headFiles.size();i++){
        if(headFiles.get(i).getPath() == path){
            inHead = true;
            headHash = headFiles.get(i).getContentHash();
            break;
        }
    }

    if(!inHead && inWorking)return ChangeType::ADDED;
    if(inHead && !inWorking)return ChangeType::DELETED;
    if(inHead && inWorking){
        std::string content = FileManager::readFile(absPath);
        std::string currentHash = Hasher::hashBlob(content);
        if(currentHash != headHash)return ChangeType::MODIFIED;
        return ChangeType::MODIFIED;
    }
    throw std::runtime_error("File does not exist: "+path);
}

void CommitService::add(const std::string& path){
    if (path.size() >= 7 && path.substr(0, 7) == ".mygit/") {
        throw std::runtime_error("Cannot add .mygit files");
    }
    if (path == ".mygit") {
        throw std::runtime_error("Cannot add .mygit");
    }

    MyArrayList<TrackedFile> headFiles;
    std::string headCommitId = getHeadCommitId();
    if(!headCommitId.empty()){
        headFiles = storage->getCommitTrackedFiles(headCommitId);
    }

    ChangeType type = determineChangeType(path,headFiles);

    

    std::string contentHash;
    if(type != ChangeType::DELETED){
        std::string content = FileManager::readFile(workingAreaPath + "/" + path);
        contentHash = Hasher::hashBlob(content);
    }

    if(type == ChangeType::MODIFIED){
        std::string headHash;
        for (int i = 0; i < headFiles.size(); i++) {
            if (headFiles.get(i).getPath() == path) {
                headHash = headFiles.get(i).getContentHash();
                break;
            }
        }
        if (contentHash == headHash) {
            throw std::runtime_error("No changes to add for: " + path);
        }
    }
    

    StagedChange c;
    c.path = path;
    c.changeType = type;
    c.contentHash = contentHash;

    storage->getStagingArea()->addOrUpdate(c);
    storage->saveStaging();
}

MyArrayList<TrackedFile> CommitService::buildCommitFiles(const std::string& parentHash)const{
    MyArrayList<TrackedFile> result;

    MyArrayList<TrackedFile> parentFiles;
    if(!parentHash.empty()){
        parentFiles = storage->getCommitTrackedFiles(parentHash);
    }

    MyArrayList<StagedChange> staged;
    std::unique_ptr<StagingArea::Iterator> it(storage->getStagingArea()->createIterator());
    while (it->hasNext()) {
        staged.add(it->next());
    }

    parentFiles.forEach([&](const TrackedFile& tf){
        bool deletedInStaging = false;
        staged.forEach([&](const StagedChange& c){
            if(c.path == tf.getPath() && c.changeType == ChangeType::DELETED){
                deletedInStaging = true;
            }
        });
        if(deletedInStaging)return;

        bool modifiedInStaging = false;
        for(int i=0;i<staged.size();i++){
            if(staged.get(i).path == tf.getPath() && staged.get(i).changeType == ChangeType::MODIFIED){
                modifiedInStaging = true;
                break;
            }
        }
        if(modifiedInStaging)return;

        TrackedFile copy = tf;
        if(tf.getIsPhysical()){
            TrackedFile newTf(tf.getPath(),tf.getContentHash(),false,parentHash);
            result.add(newTf);
        }else{
            result.add(tf);
        }
    });

     staged.forEach([&](const StagedChange& c) {
        if (c.changeType == ChangeType::ADDED || c.changeType == ChangeType::MODIFIED) {
            TrackedFile tf(c.path, c.contentHash, true, "");
            result.add(tf);
        }
       
    });

    return result;

}

std::string CommitService::computeCommitId(const std::string& parentHash,
                                           const std::string& authorName,
                                           const std::string& authorEmail,
                                           std::int64_t timestamp,
                                           const std::string& message,
                                           const MyArrayList<TrackedFile>& files) const {
    std::string content;
    content += "parent=" + parentHash + "\n";
    content += "author=" + authorName + "\n";
    content += "email=" + authorEmail + "\n";
    content += "timestamp=" + std::to_string(timestamp) + "\n";
    content += "message=" + message + "\n";
    for (int i = 0; i < files.size(); i++) {
        TrackedFile f = files.get(i);
        content += f.getPath() + "|" + f.getContentHash() + "|" +
                   (f.getIsPhysical() ? "1" : "0") + "|" + f.getSourceCommitId() + "\n";
    }
    return Hasher::hashCommit(content);

}

std::string CommitService::commit(const std::string& message){
    std::string currentBranch = getCurrentBranch();
    if (currentBranch.empty()) {
        throw std::runtime_error("Cannot commit in detached HEAD state");
    }

    if (storage->getStagingArea()->isEmpty()) {
        throw std::runtime_error("Nothing to commit");
    }

    Config config = storage->getConfig();
    if (config.getUserName().empty() || config.getUserEmail().empty()) {
        throw std::runtime_error("Please configure user.name and user.email first");
    }

     
    std::string parentHash;
    if (!storage->getBranchRef(currentBranch, parentHash)) {
        parentHash = "";  
    }

    std::int64_t timestamp = std::time(nullptr);

    MyArrayList<TrackedFile> files = buildCommitFiles(parentHash);

    std::string commitId = computeCommitId(parentHash, config.getUserName(),
                                            config.getUserEmail(), timestamp,
                                            message, files);

    Commit newCommit(commitId, parentHash, config.getUserName(),
                     config.getUserEmail(), timestamp, message);

    storage->addCommit(newCommit);
    storage->saveCommitFiles(commitId, files);

    
    storage->setBranchRef(currentBranch, commitId);

    
    if (storage->getBranchTree().getCommits(currentBranch) == nullptr) {
     
        storage->getBranchTree().addBranch(currentBranch, "", "");
    }
    storage->getBranchTree().addCommit(currentBranch, commitId);


    storage->getStagingArea()->clear();
    storage->saveStaging();

    return commitId;


}

void CommitService::log()const{
    std::string currentBranch = getCurrentBranch();
    std::string headCommitId = getHeadCommitId();

    if(headCommitId.empty()){
        std::cout << "No commits yet\n";
        return;
    }

    if(!currentBranch.empty()){
        const MyLinkedList<std::string>* commits = 
            storage->getBranchTree().getCommits(currentBranch);
        if(commits != nullptr && !commits->isEmpty()){
            commits->forEachReverse([this](const std::string& commitId){
                Commit* c = storage->findCommit(commitId);
                if(c != nullptr){
                    std::cout << "commit " << c->getCommitId().substr(0,7) << "\n";
                    std::cout << "Author: " << c->getAuthorName() << " <" << c->getAuthorEmail() << ">\n";
                    std::cout << "Date: " << c->getTimestamp() << "\n";
                    std::cout << "\n  " << c->getMessage() << "\n\n";
                }
            });
            return;
        }
    }

    std::string current = headCommitId;
    while(!current.empty()){
        Commit* c =storage->findCommit(current);
        if(c == nullptr)break;
         std::cout << "commit " << c->getCommitId().substr(0, 7) << "\n";
        std::cout << "Author: " << c->getAuthorName()
                  << " <" << c->getAuthorEmail() << ">\n";
        std::cout << "Date: " << c->getTimestamp() << "\n";
        std::cout << "\n    " << c->getMessage() << "\n\n";
        current = c->getParentHash();
    }
}

void CommitService::show(const std::string& commitId){
    Commit* c = storage->findCommit(commitId);
    if (c == nullptr) {
        throw std::runtime_error("Commit not found: " + commitId);
    }

     std::cout << "commit " << c->getCommitId() << "\n";
    std::cout << "Parent: " << c->getParentHash() << "\n";
    std::cout << "Author: " << c->getAuthorName()
              << " <" << c->getAuthorEmail() << ">\n";
    std::cout << "Date: " << c->getTimestamp() << "\n";
    std::cout << "\n    " << c->getMessage() << "\n\n";

    MyArrayList<TrackedFile> files = storage->getCommitTrackedFiles(commitId);
    std::cout << "Files (" << files.size() << "):\n";
    for(int i=0;i<files.size();i++){
        TrackedFile f = files.get(i);
        std::cout << " " << f.getPath();
        if(f.getIsPhysical()){
            std::cout << "[physical]";
        }else{
            std::cout << "[pointer ->" << f.getSourceCommitId().substr(0,7) << "]";
        }
        std::cout << "\n";
    }
}