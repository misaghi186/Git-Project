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
    MyStack<std::string> operationStack;
    std::string undoFilePath;

    void loadStack();
    void saveStack();

public:
    explicit UndoService(IRepositoryStorage* storage,CommitService* commitService);

    void recordOperation(const std::string& op);
    void undo();
    bool hasUndo()const;

};

#endif