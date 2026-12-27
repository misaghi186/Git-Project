#ifndef UNDOSERVICE_H
#define UNDOSERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "service/CommitService.h"
#include "storage/FileManager.h"
#include "datastructures/MyStack.h"

class UndoService{
private:
    IRepositoryStorage* storage;
    CommitService* commitService;
    MyStack<std::string> undoStack;
    std::string undoFilePath;

    void loadStack();
    void saveStack();

public:
    explicit UndoService(IRepositoryStorage* storage,CommitService* commitService);
    void pushUndo(const std::string& branchName,const std::string& commitId);
    void undo();
    bool hasUndo()const;

};

#endif