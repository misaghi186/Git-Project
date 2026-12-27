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
    
    if (storage->getMergeState() != nullptr &&
        storage->getMergeState()->getStatus() != MergeStatus::READY_TO_COMMIT) {
        throw std::runtime_error("Cannot commit: unresolved merge conflicts");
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

    if (storage->getMergeState() != nullptr &&
    storage->getMergeState()->getStatus() == MergeStatus::READY_TO_COMMIT) {
    storage->clearMergeState();
    storage->save();
}

    storage->getStagingArea()->clear();
    storage->saveStaging();

    return commitId;


}



void CommitService::revert(const std::string& commitId) {
    Commit* target = storage->findCommit(commitId);

    if (target == nullptr) {
        MyArrayList<Commit> all = storage->getAllCommits();
        for (int i = 0; i < all.size(); i++) {
            Commit cm = all.get(i);
            if (cm.getCommitId().size() >= commitId.size() &&
                cm.getCommitId().substr(0, commitId.size()) == commitId) {
                target = storage->findCommit(cm.getCommitId());
                break;
            }
        }
    }

    if (target == nullptr) {
        throw std::runtime_error("Commit not found: " + commitId);
    }

   
    std::string fullCommitId = target->getCommitId();
    std::string parentHash = target->getParentHash();
    if (parentHash.empty()) {
        throw std::runtime_error("Cannot revert initial commit");
    }

    MyArrayList<TrackedFile> targetFiles = storage->getCommitTrackedFiles(fullCommitId);
    MyArrayList<TrackedFile> parentFiles = storage->getCommitTrackedFiles(parentHash);

    MyArrayList<std::string> changedFiles;

    targetFiles.forEach([&](const TrackedFile& tf) {
        bool inParent = false;
        parentFiles.forEach([&](const TrackedFile& pf) {
            if (pf.getPath() == tf.getPath()) inParent = true;
        });
        if (!inParent) changedFiles.add(tf.getPath());
    });

    parentFiles.forEach([&](const TrackedFile& pf) {
        bool inTarget = false;
        targetFiles.forEach([&](const TrackedFile& tf) {
            if (tf.getPath() == pf.getPath()) inTarget = true;
        });
        if (!inTarget) changedFiles.add(pf.getPath());
    });

    targetFiles.forEach([&](const TrackedFile& tf) {
        parentFiles.forEach([&](const TrackedFile& pf) {
            if (pf.getPath() == tf.getPath() && pf.getContentHash() != tf.getContentHash()) {
                changedFiles.add(tf.getPath());
            }
        });
    });

    std::string headCommitId = getHeadCommitId();
    if (headCommitId.empty()) {
        throw std::runtime_error("No HEAD commit");
    }

    MyArrayList<TrackedFile> headFiles = storage->getCommitTrackedFiles(headCommitId);

    changedFiles.forEach([&](const std::string& path) {
        std::string headHash;
        bool inHead = false;
        headFiles.forEach([&](const TrackedFile& hf) {
            if (hf.getPath() == path) { inHead = true; headHash = hf.getContentHash(); }
        });
        std::string targetHash;
        bool inTarget = false;
        targetFiles.forEach([&](const TrackedFile& tf) {
            if (tf.getPath() == path) { inTarget = true; targetHash = tf.getContentHash(); }
        });

        if (inHead && inTarget && headHash != targetHash) {
            throw std::runtime_error("Cannot revert: file " + path + " was modified in later commits");
        }
        if (!inHead && inTarget) {
            throw std::runtime_error("Cannot revert: file " + path + " was deleted in later commits");
        }
        if (inHead && !inTarget) {
            throw std::runtime_error("Cannot revert: file " + path + " was added in later commits");
        }
    });

    storage->getStagingArea()->clear();

    changedFiles.forEach([&](const std::string& path) {
        bool inParent = false;
        parentFiles.forEach([&](const TrackedFile& pf) {
            if (pf.getPath() == path) inParent = true;
        });

        if (inParent) {
            std::string content = storage->readCommitFileContent(parentHash, path);
            FileManager::writeFile(workingAreaPath + "/" + path, content);

            StagedChange c;
            c.path = path;
            c.changeType = ChangeType::MODIFIED;
            c.contentHash = Hasher::hashBlob(content);
            storage->getStagingArea()->addOrUpdate(c);
        } else {
            std::string absPath = workingAreaPath + "/" + path;
            if (FileManager::fileExists(absPath)) {
                FileManager::deleteFile(absPath);
            }

            StagedChange c;
            c.path = path;
            c.changeType = ChangeType::DELETED;
            c.contentHash = "";
            storage->getStagingArea()->addOrUpdate(c);
        }
    });

    storage->saveStaging();

    std::string revertMessage = "Revert \"" + target->getMessage() + "\"";
    commit(revertMessage);
}

void CommitService::updateWorkingArea(const std::string& commitId) {
    MyArrayList<TrackedFile> commitFiles = storage->getCommitTrackedFiles(commitId);

    MyArrayList<std::string> workingFiles = FileManager::listFilesRecursive(workingAreaPath);
    MyArrayList<std::string> workingRelative;
    workingFiles.forEach([&](const std::string& absPath) {
        std::string rel = absPath.substr(workingAreaPath.size() + 1);
        for (std::size_t i = 0; i < rel.size(); i++) {
            if (rel[i] == '\\') rel[i] = '/';
        }
        if (rel.size() >= 7 && rel.substr(0, 7) == ".mygit/") return;
        if (rel == ".mygit") return;
        workingRelative.add(rel);
    });

    workingRelative.forEach([&](const std::string& path) {
        bool inCommit = false;
        commitFiles.forEach([&](const TrackedFile& tf) {
            if (tf.getPath() == path) inCommit = true;
        });
        if (!inCommit) {
            FileManager::deleteFile(workingAreaPath + "/" + path);
        }
    });

    commitFiles.forEach([&](const TrackedFile& tf) {
        std::string content = storage->readCommitFileContent(commitId, tf.getPath());
        std::string absPath = workingAreaPath + "/" + tf.getPath();
        std::size_t lastSlash = absPath.find_last_of('/');
        if (lastSlash != std::string::npos) {
            FileManager::createDirectory(absPath.substr(0, lastSlash));
        }
        FileManager::writeFile(absPath, content);
    });
}

void CommitService::reset(const std::string& commitId,const std::string& mode){
    std::string currentBranch = getCurrentBranch();
    if (currentBranch.empty()) {
        throw std::runtime_error("Cannot reset in detached HEAD state");
    }

    if (storage->getMergeState() != nullptr) {
        throw std::runtime_error("Cannot reset: merge in progress");
    }

    Commit* target = storage->findCommit(commitId);
    if(target == nullptr){
        MyArrayList<Commit> all = storage->getAllCommits();
        for(int i=0;i<all.size();i++){
            Commit cm = all.get(i);
            if(cm.getCommitId().size() >= commitId.size() &&
                cm.getCommitId().substr(0,commitId.size()) == commitId){
                    target = storage->findCommit(cm.getCommitId());
                    break;
                }
        }
    }
    if (target == nullptr) {
        throw std::runtime_error("Commit not found: " + commitId);
    }

    std::string fullCommitId = target->getCommitId();

    std::string headCommitId = getHeadCommitId();
    bool isAncestor = false;
    std::string current = headCommitId;
    while(!current.empty()){
        if(current == fullCommitId){isAncestor = true;break;}
        Commit* c = storage->findCommit(current);
        if (c == nullptr) break;
        current = c->getParentHash();
    }

    if (!isAncestor) {
        throw std::runtime_error("Commit is not in current branch history: " + commitId);
    }


    if(mode == "hard"){
        std::cout << "This will discard uncommitted changes. Continue? (y/n): ";
        std::string answer;
        std::getline(std::cin,answer);
        if(answer != "y" && answer != "Y"){
            std::cout << "Aborted.\n";
            return;
        }
    }

    storage->setBranchRef(currentBranch, fullCommitId);

    if(mode == "soft"){
        storage->getStagingArea()->clear();
        storage->saveStaging();
    }else if(mode == "mixed"){
        storage->getStagingArea()->clear();
        storage->saveStaging();
    }else if(mode == "hard"){
        updateWorkingArea(fullCommitId);
        storage->getStagingArea()->clear();
        storage->saveStaging();
    }

    storage->load();
    storage->save();


}