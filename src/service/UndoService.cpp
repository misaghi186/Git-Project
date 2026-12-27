#include "UndoService.h"
#include <iostream>
#include <stdexcept>

UndoService::UndoService(IRepositoryStorage* storage,CommitService* commitService)
    :storage(storage),commitService(commitService),
    undoFilePath(storage->getWorkingAreaPath()+ "/.mygit/UNDO_STACK"){
        loadStack();
    }

void UndoService::loadStack(){
    if (!FileManager::fileExists(undoFilePath)) return;
    std::string content = FileManager::readFile(undoFilePath);

    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;
        if (line.empty()) continue;
        undoStack.push(line); 
    }
}

void UndoService::saveStack(){
    std::string content;
    undoStack.forEach([&content](const std::string& op){
        content += op + "\n";
    });
    FileManager::writeFile(undoFilePath, content);
}

void UndoService::pushUndo(const std::string& branchName,const std::string& commitId){
    undoStack.push(branchName + " " + commitId);
    saveStack();
}

bool UndoService::hasUndo() const {
    return !undoStack.isEmpty();
}

void UndoService::undo(){
    if(undoStack.isEmpty()){
        throw std::runtime_error("Nothing to undo");
    }

    std::string top = undoStack.peek();
    std::size_t sep = top.find(' ');
    if(sep == std::string::npos){
        throw std::runtime_error("Invalid undo stack entry: " + top);
    }
    std::string branchName = top.substr(0,sep);
    std::string commitId = top.substr(sep+1);

    std::string head = storage->getHead();
    const std::string prefix = "ref: refs/heads/";
    std::string currentBranch;
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        currentBranch = head.substr(prefix.size());
    }
    if (branchName != currentBranch) {
        throw std::runtime_error("Undo top is for branch '" + branchName +
                                  "', not current branch '" + currentBranch + "'");
    }

    commitService->reset(commitId,"hard");

    undoStack.pop();
    saveStack();

    std::cout << "Undo: reset " << branchName << " to " << commitId.substr(0, 7) << "\n";
}