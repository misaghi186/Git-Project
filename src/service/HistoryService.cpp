#include "HistoryService.h"
#include "datastructures/MyTrie.h"
#include "datastructures/MyPriorityQueue.h"
#include "datastructures/MyHashMap.h"
#include <iostream>
#include <memory>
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

void HistoryService::searchByPrefix(const std::string& prefix){
    MyTrie trie;

    std::unique_ptr<RefTable::Iterator> it(storage->getRefTable()->createIterator());
    while (it->hasNext()) {
        std::string branchName, commitId;
        it->next(branchName, commitId);
        trie.insertBranch(branchName);
    }

    MyArrayList<Commit> allCommits = storage->getAllCommits();
    allCommits.forEach([&](const Commit& c){
         const std::string& msg = c.getMessage();
        std::string word;
        for (std::size_t i = 0; i <= msg.size(); i++) {
            if (i == msg.size() || msg[i] == ' ' || msg[i] == '\t' || msg[i] == '\n') {
                if (!word.empty()) {
                    trie.insertCommitWord(word, c.getCommitId());
                    word.clear();
                }
            } else {
                word += msg[i];
            }
        }
    });

     MyArrayList<std::string> branches = trie.searchBranchesByPrefix(prefix);
    std::cout << "Branches:\n";
    branches.forEach([](const std::string& b) {
        std::cout << "  " << b << "\n";
    });

    MyArrayList<std::string> commitIds = trie.searchCommitsByPrefix(prefix);

    MyHashMap seen;
    MyArrayList<std::string> uniqueCommits;
    commitIds.forEach([&](const std::string& id){
        if(!seen.containsKey(id)){
            seen.put(id,"1");
            uniqueCommits.add(id);
        }
    });

    struct SearchResult
    {
         std::string commitId;
        std::int64_t timestamp;
        bool operator<(const SearchResult& other) const { return timestamp < other.timestamp; }
        bool operator>(const SearchResult& other) const { return timestamp > other.timestamp; }
        bool operator>=(const SearchResult& other) const { return timestamp >= other.timestamp; }
    };

    MyPriorityQueue<SearchResult> pq;
    uniqueCommits.forEach([&](const std::string& id) {
        Commit* c = storage->findCommit(id);
        if (c != nullptr) {
            SearchResult r;
            r.commitId = id;
            r.timestamp = c->getTimestamp();
            pq.insert(r);
        }
    });

     std::cout << "Commits:\n";
    while (!pq.isEmpty()) {
        SearchResult r;
        pq.extractMax(r);
        Commit* c = storage->findCommit(r.commitId);
        if (c != nullptr) {
            std::cout << "  " << r.commitId.substr(0, 7) << ": " << c->getMessage() << "\n";
        }
    }
    
}   


std::string HistoryService::logToString() const {
    std::string currentBranch = getCurrentBranch();
    std::string headCommitId = getHeadCommitId();
    std::string result = "log:\n";

    if (headCommitId.empty()) {
        result += "No commits yet\n";
        return result;
    }

    if (!currentBranch.empty()) {
        const MyLinkedList<std::string>* commits = storage->getBranchTree().getCommits(currentBranch);
        if (commits != nullptr && !commits->isEmpty()) {
            commits->forEachReverse([&result, this](const std::string& commitId) {
                Commit* c = storage->findCommit(commitId);
                if (c != nullptr) {
                    result += "commit " + c->getCommitId().substr(0, 7) + "\n";
                    result += "Author: " + c->getAuthorName() + " <" + c->getAuthorEmail() + ">\n";
                    std::time_t t = c->getTimestamp();
                    result += "Date: " + std::string(std::ctime(&t));
                    result += "\n  " + c->getMessage() + "\n\n";
                }
            });
            return result;
        }
    }

    std::string current = headCommitId;
    while (!current.empty()) {
        Commit* c = storage->findCommit(current);
        if (c == nullptr) break;
        result += "commit " + c->getCommitId().substr(0, 7) + "\n";
        result += "Author: " + c->getAuthorName() + " <" + c->getAuthorEmail() + ">\n";
        result += "Date: " + std::to_string(c->getTimestamp()) + "\n";
        result += "\n    " + c->getMessage() + "\n\n";
        current = c->getParentHash();
    }
    return result;
}