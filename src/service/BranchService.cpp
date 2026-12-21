#include "BranchService.h"
#include "storage/FileManager.h"
#include "algorithms/Hasher.h"
#include "core/TrackedFile.h"
#include "core/StagingArea.h"
#include "datastructures/MyPriorityQueue.h"
#include <stdexcept>
#include <iostream>
#include <memory>

BranchService::BranchService(IRepositoryStorage* storage)
    :storage(storage),workingAreaPath(storage->getWorkingAreaPath()){
        if (!workingAreaPath.empty() && workingAreaPath.back() == '/') {
        workingAreaPath.pop_back();
        }
    }

std::string BranchService::getCurrentBranch()const{
    std::string head = storage->getHead();
    std::string prefix = "ref: refs/heads/";
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        return head.substr(prefix.size());
    }
    return ""; 
}

std::string BranchService::getHeadCommitId()const{
    std::string branch = getCurrentBranch();
    if(!branch.empty()){
        std::string commitId;
        if (storage->getBranchRef(branch, commitId)) return commitId;
        return "";
    }
    return storage->getHead();
}

void BranchService::updateWorkingArea(const std::string& commitId){
    MyArrayList<TrackedFile> commitFiles = storage->getCommitTrackedFiles(commitId);

    MyArrayList<std::string> workingFiles = FileManager::listFilesRecursive(workingAreaPath);
    MyArrayList<std::string> workingRelative;
    workingFiles.forEach([&](const std::string& absPath){
        std::string rel = absPath.substr(workingAreaPath.size()+1);
        if (rel.size() >= 7 && rel.substr(0, 7) == ".mygit/") return;
        if (rel == ".mygit") return;
        workingRelative.add(rel);
    });

    workingRelative.forEach([&](const std::string& path){
        bool inCommit = false;
        commitFiles.forEach([&](const TrackedFile& tf){
            if (tf.getPath() == path) inCommit = true;
        });
        if (!inCommit) {
            FileManager::deleteFile(workingAreaPath + "/" + path);
        }
    });

    commitFiles.forEach([&](const TrackedFile& tf){
        std::string content = storage->readCommitFileContent(commitId, tf.getPath());
        std::string absPath = workingAreaPath + "/" + tf.getPath();
        std::size_t lastSlash = absPath.find_last_of('/');
        if (lastSlash != std::string::npos) {
            FileManager::createDirectory(absPath.substr(0, lastSlash));
        }
        FileManager::writeFile(absPath, content);
    });
}

void BranchService::branch(){
    std::string currentBranch = getCurrentBranch();
    std::unique_ptr<RefTable::Iterator> it(storage->getRefTable()->createIterator());
    while(it->hasNext()){
        std::string branchName,commitId;
        it->next(branchName,commitId);
        if(branchName == currentBranch){
            std::cout << "* " << branchName << "\n"; 
        }else{
            std::cout << " " << branchName << "\n";
        }
    }
}

void BranchService::branch(const std::string& branchName) {
    std::string currentBranch = getCurrentBranch();
    if (currentBranch.empty()) {
        throw std::runtime_error("Cannot create branch in detached HEAD state");
    }

    if(storage->branchExists(branchName)){
        throw std::runtime_error("Branch already exists: " + branchName);
    }

    std::string headCommitId = getHeadCommitId();
    if (headCommitId.empty()) {
        throw std::runtime_error("Cannot create branch: no commits yet");
    }

    storage->getBranchTree().addBranch(branchName,currentBranch,headCommitId);

    storage->setBranchRef(branchName,headCommitId);
}

void BranchService::checkout(const std::string& name){
    if (!storage->getStagingArea()->isEmpty()) {
        throw std::runtime_error("Please commit or clear staging before checkout");
    }

    if(storage->branchExists(name)){
        std::string commitId;
        storage->getBranchRef(name,commitId);

        updateWorkingArea(commitId);

        storage->setHead("ref: refs/heads/"+name);
        storage->save();
    }else if(storage->findCommit(name)!= nullptr){
        updateWorkingArea(name);
        storage->setHead(name);
        storage->save();
    }else{
        throw std::runtime_error("Branch or commit not found: " + name);
    }

}

struct SearchResult
{
    std::string commitId;
    std::string message;
    int score;

    bool operator<(const SearchResult& other)const{
        return score < other.score;
    }
    bool operator>(const SearchResult& other)const{
        return score > other.score;
    }
};

void BranchService::search(const std::string& keyword){
    MyArrayList<Commit> allCommits = storage->getAllCommits();
    MyPriorityQueue<SearchResult> pq;

    allCommits.forEach([&](const Commit& c){
        int score=0;
        const std::string& msg = c.getMessage();
        std::size_t pos = msg.find(keyword);
        while(pos != std::string::npos){
            score++;
            pos = msg.find(keyword,pos+1);
        }
        if(score >0){
            SearchResult r;
            r.commitId = c.getCommitId();
            r.message = c.getMessage();
            r.score = score;
            pq.insert(r);
        }
    });

    while(!pq.isEmpty()){
        SearchResult r;
        pq.extractMax(r);
         std::cout << r.commitId.substr(0, 7) << " (" << r.score << "): "
                  << r.message << "\n";
    }
}
