#ifndef HISTORYSERVICE_H
#define HISTORYSERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyPriorityQueue.h"

class HistoryService{
private:
    IRepositoryStorage* storage;
    std::string workingAreaPath;

    std::string getCurrentBranch()const;
    std::string getHeadCommitId()const;

public:
    explicit HistoryService(IRepositoryStorage* storage);

    void log()const;
    void show(const std::string& commitId);
    void search(const std::string& keyword);
    void searchByPrefix(const std::string& prefix);
    std::string logToString()const;
};

#endif