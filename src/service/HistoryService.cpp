#include "HistoryService.h"
#include <iostream>
#include <stdexcept>
#include <ctime>

HistoryService::HistoryService(IRepositoryStorage* storage)
    :storage(storage),workingAreaPath(storage->getWorkingAreaPath()){
         if (!workingAreaPath.empty() && workingAreaPath.back() == '/') {
        workingAreaPath.pop_back();
    }
    }

std::string HistoryService::getCurrentBranch()const{
    std::string head = storage->getHead();
    const std::string prefix = "ref: refs/heads/";
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        return head.substr(prefix.size());
    }
    return "";
}

std::string HistoryService::getHeadCommitId()const{
    std::string branch = getCurrentBranch();
      if (!branch.empty()) {
        std::string commitId;
        if (storage->getBranchRef(branch, commitId)) return commitId;
        return "";
    }
    return storage->getHead();
}


void HistoryService::log()const{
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
                    std::time_t t = c->getTimestamp();
                    std::cout << "Date: " << std::ctime(&t);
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

void HistoryService::show(const std::string& commitId) {
    Commit* c = storage->findCommit(commitId);

    if (c == nullptr) {
        MyArrayList<Commit> all = storage->getAllCommits();
        for (int i = 0; i < all.size(); i++) {
            Commit cm = all.get(i);
            if (cm.getCommitId().size() >= commitId.size() &&
                cm.getCommitId().substr(0, commitId.size()) == commitId) {
                c = storage->findCommit(cm.getCommitId());
                break;
            }
        }
    }

    if (c == nullptr) {
        throw std::runtime_error("Commit not found: " + commitId);
    }

    std::cout << "commit " << c->getCommitId() << "\n";
    std::cout << "Parent: " << c->getParentHash() << "\n";
    std::cout << "Author: " << c->getAuthorName()
              << " <" << c->getAuthorEmail() << ">\n";
    std::cout << "Date: " << c->getTimestamp() << "\n";
    std::cout << "\n    " << c->getMessage() << "\n\n";

    
    
    MyArrayList<TrackedFile> files = storage->getCommitTrackedFiles(c->getCommitId());
    std::cout << "Files (" << files.size() << "):\n";
    for (int i = 0; i < files.size(); i++) {
        TrackedFile f = files.get(i);
        std::cout << " " << f.getPath();
        if (f.getIsPhysical()) {
            std::cout << "[physical]";
        } else {
            std::cout << "[pointer -> " << f.getSourceCommitId().substr(0, 7) << "]";
        }
        std::cout << "\n";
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
    bool operator>=(const SearchResult& other) const {
        return score >= other.score;
    }
};

void HistoryService::search(const std::string& keyword){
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