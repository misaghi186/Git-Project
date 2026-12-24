#include "UndoService.h"
#include <iostream>
#include <stdexcept>

UndoService::UndoService(IRepositoryStorage* storage,CommitService* commitService)
    :storage(storage),commitService(commitService),
    undoFilePath(storage->getWorkingAreaPath()+ "/.mygit/undo.log"){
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
        operationStack.push(line); 
    }
}

void UndoService::saveStack(){
    std::string content;
    operationStack.forEach([&content](const std::string& op){
        content += op + "\n";
    });
    FileManager::writeFile(undoFilePath, content);
}

void UndoService::recordOperation(const std::string& op){
    operationStack.push(op);
    saveStack();
}

bool UndoService::hasUndo() const {
    return !operationStack.isEmpty();
}

void UndoService::undo(){
    if(operationStack.isEmpty()){
        throw std::runtime_error("Nothing to undo");
    }

    std::string op = operationStack.pop();
    
    std::size_t sep = op.find(':');
    if (sep == std::string::npos) {
        throw std::runtime_error("Invalid operation: " + op);
    }
    std::string type = op.substr(0, sep);
    std::string data = op.substr(sep + 1);

    if(type == "add"){
        if (storage->getStagingArea()->remove(data)) {
            storage->saveStaging();
            std::cout << "Undo add: " << data << "\n";
        } else {
            throw std::runtime_error("Cannot undo add: " + data);
        }
    }else if(type == "commit"){
         Commit* c = storage->findCommit(data);
        if (c == nullptr) {
            throw std::runtime_error("Commit not found: " + data);
        }
        std::string parentHash = c->getParentHash();
        if (parentHash.empty()) {
            throw std::runtime_error("Cannot undo initial commit");
        }
        commitService->reset(parentHash, true);
        std::cout << "Undo commit: " << data << "\n";
    }else{
        throw std::runtime_error("Unknown operation: " + type);
    }
    saveStack();
}