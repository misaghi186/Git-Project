#include "ConsoleView.h"
#include <iostream>
#include <stdexcept>

#include "../datastructures/MyArrayList.h"
#include  "storage/FileManager.h"

static std::string resolvePath(const std::string& currentDir,const std::string& target){
    if (target.empty())return currentDir;
    if (target[0] == '/') return target.substr(1);

    std::string full = currentDir.empty() ? target : currentDir + "/" + target;

    MyArrayList<std::string> parts;
    std::size_t pos =0;
    while (pos < full.size())
    {
        std::size_t end = full.find('/', pos);
        if (end == std::string::npos) end = full.size();
        std::string part = full.substr(pos, end - pos);
        pos = end + 1;
        if (part.empty() || part == ".") continue;
        if (part == "..") {
            if (!parts.isEmpty()) parts.remove(parts.size() - 1);
        } else {
            parts.add(part);
        }
    }

    std::string result;
    for (int i = 0; i < parts.size(); i++) {
        if (i > 0) result += "/";
        result += parts.get(i);
    }
    return result;
}

ConsoleView::ConsoleView(IRepositoryStorage* storage,BotService* botService)
    : storage(storage),
      botService(botService),
      repoService(new RepositoryService(storage)),
      workspaceService(new WorkspaceService(storage)),
      commitService(new CommitService(storage)),
      branchService(new BranchService(storage)),
      mergeService(new MergeService(storage)),
      remoteService(new RemoteService(storage)),
      historyService(new HistoryService(storage)),
      undoService(new UndoService(storage,commitService)),
      currentDir("")
{
    std::string path = storage->getWorkingAreaPath() + "/.mygit/CURRENT_DIR";
    if (FileManager::fileExists(path)) {
        currentDir = FileManager::readFile(path);
        while (!currentDir.empty() && (currentDir.back() == '\n' || currentDir.back() == '\r')) {
            currentDir.pop_back();
        }
    }
}

ConsoleView::~ConsoleView() {
    delete repoService;
    delete workspaceService;
    delete commitService;
    delete branchService;
    delete mergeService;
    delete remoteService;
    delete historyService;
    delete undoService;
}

static std::string getCurrentBranch(IRepositoryStorage* storage){
    std::string head = storage->getHead();
    const std::string prefix = "ref: refs/heads/";
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        return head.substr(prefix.size());
    }
    return "";
}

int ConsoleView::run(int argc,char* argv[]){
    if(argc <2){
        std::cout << "Usage: mygit <command> [args...]\n";
        return 1;
    }

    std::string command = argv[1];

    

    try{
        if (command == "touch"){
        if (argc <3) throw std::runtime_error("Usage: touch <file>");
        std::string path = resolvePath(currentDir, argv[2]);
        FileManager::writeFile(storage->getWorkingAreaPath() + "/" + path, "");
        return 0;
        }
        else if(command == "write"){
            bool append = false;
            std::string file,text;
            for(int i=2;i< argc;i++){
                if (std::string(argv[i]) == "-a") append = true;
            else if (file.empty()) file = argv[i];
            else { text = argv[i]; break; }
            }
            if (file.empty() || text.empty()) {
            throw std::runtime_error("Usage: write [-a] <file> \"<text>\"");
            }
            std::string path = resolvePath(currentDir, file);
            std::string processed;
        for (std::size_t i = 0; i < text.size(); i++) {
            if (text[i] == '\\' && i + 1 < text.size() && text[i+1] == 'n') {
                processed += '\n';
                i++;
            } else {
                processed += text[i];
            }
        }
        if (append) FileManager::appendToFile(storage->getWorkingAreaPath() + "/" + path, processed);
        else FileManager::writeFile(storage->getWorkingAreaPath() + "/" + path, processed);
        return 0;
        }  
        else if(command == "cat"){
            if (argc < 3) throw std::runtime_error("Usage: cat <file>");
            std::string path = resolvePath(currentDir,argv[2]);
            std::cout << FileManager::readFile(storage->getWorkingAreaPath()+ "/"+path);
            
        } 
        else if(command == "mkdir"){
            if (argc < 3) throw std::runtime_error("Usage: mkdir <dir>");
            std::string path = resolvePath(currentDir, argv[2]);
            FileManager::createDirectory(storage->getWorkingAreaPath() + "/" + path);
        }else if(command == "cd"){
            if (argc < 3) throw std::runtime_error("Usage: cd <dir>");
            std::string target = argv[2];
            if(target == "/"){
                currentDir = "";
            }else if(target == ".."){
                if(!currentDir.empty()){
                    std::size_t lastSlash = currentDir.find_last_of('/');
                    if (lastSlash == std::string::npos) currentDir = "";
                    else currentDir = currentDir.substr(0, lastSlash);
                }
            }else{
                 std::string path = resolvePath(currentDir, target);
            if (!FileManager::directoryExists(storage->getWorkingAreaPath() + "/" + path)) {
                throw std::runtime_error("Directory not found: " + path);
            }
            currentDir = path;
            }
            FileManager::writeFile(storage->getWorkingAreaPath() + "/.mygit/CURRENT_DIR", currentDir);
        }else if(command == "ls"){
            std::string path = (argc >=3) ? resolvePath(currentDir,argv[2]) : currentDir;
            MyArrayList<std::string> entries = FileManager::listDirectory(storage->getWorkingAreaPath() + "/" + path);
            entries.forEach([](const std::string& e) { std::cout << e << "\n"; });
        }else if(command == "rm"){
            bool recursive = false;
            std::string target;
            for(int i=2;i<argc;i++){
                if(std::string(argv[i]) == "-r") recursive = true;
                else {target = argv[i];break;}
            }
            if (target.empty()) throw std::runtime_error("Usage: rm [-r] <path>");
            std::string path = resolvePath(currentDir, target);
            if (path == ".mygit" || path.substr(0, 7) == ".mygit/") {
            throw std::runtime_error("Cannot remove .mygit");
            }
            if(recursive) FileManager::removeDirectory(storage->getWorkingAreaPath() + "/" + path);
            else FileManager::deleteFile(storage->getWorkingAreaPath() + "/" + path);
        }
        else if(command == "init"){
            repoService->init();
            FileManager::writeFile(storage->getWorkingAreaPath() + "/.mygit/CURRENT_DIR", "");
            std::cout << "Initialized empty mygit repository\n";
        }else if(command == "config"){
            if(argc >= 4){
                repoService->setConfigKey(argv[2],argv[3]);
            }else if(argc == 3){
                std::cout << repoService->getConfigKey(argv[2]) << "\n";
            }
        }else if(command == "status"){
            WorkspaceService::StatusResult result = workspaceService->status();
            std::string branch = getCurrentBranch(storage);
            if (branch.empty()) {
                std::cout << "HEAD detached at " << storage->getHead().substr(0, 7) << "\n";
            } else {
                std::cout << "On branch " << branch << "\n";
            }

            if(!result.stagedAdded.isEmpty() || !result.stagedModified.isEmpty() || !result.stagedDeleted.isEmpty()){
                 std::cout << "Changes to be committed:\n";
                result.stagedAdded.forEach([](const std::string& f) {
                    std::cout << "  new file:   " << f << "\n";
                });
                result.stagedModified.forEach([](const std::string& f) {
                    std::cout << "  modified:   " << f << "\n";
                });
                result.stagedDeleted.forEach([](const std::string& f) {
                    std::cout << "  deleted:    " << f << "\n";
                });

            }

            if (!result.modifiedNotStaged.isEmpty() ||
                !result.deletedNotStaged.isEmpty()) {
                std::cout << "Changes not staged for commit:\n";
                result.modifiedNotStaged.forEach([](const std::string& f) {
                    std::cout << "  modified:   " << f << "\n";
                });
                result.deletedNotStaged.forEach([](const std::string& f) {
                    std::cout << "  deleted:    " << f << "\n";
                });
            }

             if (!result.untracked.isEmpty()) {
                std::cout << "Untracked files:\n";
                result.untracked.forEach([](const std::string& f) {
                    std::cout << "  " << f << "\n";
                });
            }
        }else if(command == "ls-files"){
            MyArrayList<std::string> files = workspaceService->lsFiles();
            files.forEach([](const std::string& f) {
                std::cout << f << "\n";
            });
        }else if(command == "add"){
            if (argc < 3) throw std::runtime_error("Usage: mygit add <file>");
            std::string path = resolvePath(currentDir,argv[2]);
            commitService->add(path);
        }else if(command == "commit"){
            std::string message;
            for(int i=2;i< argc;i++){
                if(std::string(argv[i]) == "-m" && i+1 <argc){
                    message = argv[i+1];
                    break;
                }
            }
            if(message.empty()){
                throw std::runtime_error("Usage: mygit commit -m \"message\"");
            }

            std::string currentBranch = getCurrentBranch(storage);
            std::string previousCommit;
            storage->getBranchRef(currentBranch,previousCommit);

            std::string commitId = commitService->commit(message);
            undoService->pushUndo(currentBranch,previousCommit);
            std::cout << "Committed " << commitId.substr(0, 7) << "\n";
        }else if(command == "log"){
            historyService->log();
        }else if(command == "show"){
            if (argc < 3) throw std::runtime_error("Usage: mygit show <commitId>");
            historyService->show(argv[2]);
        }else if(command == "revert"){
            if (argc < 3) throw std::runtime_error("Usage: mygit revert <commitId>");
            std::string currentBranch = getCurrentBranch(storage);
            std::string previousCommit;
            storage->getBranchRef(currentBranch,previousCommit);

            commitService->revert(argv[2]);
            undoService->pushUndo(currentBranch,previousCommit);
        }else if(command == "branch"){
            if(argc >= 3)branchService->branch(argv[2]);
            else branchService->branch();
        }else if(command == "checkout"){
            if (argc < 3) throw std::runtime_error("Usage: mygit checkout <name>");
            branchService->checkout(argv[2]);
        }else if(command == "tree"){
            if( argc >= 3 && std::string(argv[2]) == "--files"){
                workspaceService->fileTree();
            }else if(argc >=3){
                std::string path = resolvePath(currentDir,argv[2]);
                workspaceService->fileTree(path);
            }else{
                branchService->branchTree();    
            }
        }
        else if(command == "search"){
            if (argc < 3) throw std::runtime_error("Usage: mygit search <keyword>");
            if(std::string(argv[2]) == "--prefix"){
              if (argc < 4) throw std::runtime_error("Usage: mygit search --prefix \"<prefix>\"");
              historyService->searchByPrefix(argv[3]);  
            }else{
                historyService->search(argv[2]);
            }
        }else if(command == "merge"){
            if (argc < 3) throw std::runtime_error("Usage: mygit merge <branch>");
            std::string currentBranch = getCurrentBranch(storage);
            std::string previousCommit;
            storage->getBranchRef(currentBranch,previousCommit);

            mergeService->merge(argv[2]);
            undoService->pushUndo(currentBranch,previousCommit);
            if (botService != nullptr && storage->getMergeState() != nullptr &&
        storage->getMergeState()->getStatus() == MergeStatus::CONFLICTED) {
        int count = storage->getMergeConflicts().size();
        botService->notifyConflict(count);
    }
        }else if(command == "resolve"){
            if (argc < 4) {
                throw std::runtime_error("Usage: mygit resolve <file> --ours|--theirs|--manual");
            }
            std::string filePath = resolvePath(currentDir,argv[2]);
            std::string resolutionStr = argv[3];
            ConflictResolution res;
            if(resolutionStr == "--ours") res = ConflictResolution::OURS;
            else if (resolutionStr == "--theirs") res = ConflictResolution::THEIRS;
            else if (resolutionStr == "--manual") res = ConflictResolution::MANUAL;
            else throw std::runtime_error("Invalid resolution: " + resolutionStr);
            mergeService->resolve(filePath,res);
        }else if(command == "remote"){
            if (argc >= 3) remoteService->remote(argv[2]);
            else remoteService->remote();
        }else if(command == "push"){
            remoteService->push();
            if (botService != nullptr) {
                std::string branch = getCurrentBranch(storage);
                std::string commitId;
                storage->getBranchRef(branch, commitId);
                botService->notifyPush(branch, commitId);
        }
        }else if(command == "pull"){
            std::string currentBranch = getCurrentBranch(storage);
            std::string previousCommit;
            storage->getBranchRef(currentBranch,previousCommit);

            remoteService->pull();
            undoService->pushUndo(currentBranch,previousCommit);
        }else if(command == "clone"){
            if (argc < 3) throw std::runtime_error("Usage: mygit clone <url>");
            remoteService->clone(argv[2]);
        }else if(command == "reset"){
            if(argc >=3 && std::string(argv[2]) == "--undo"){
                undoService->undo();
                return 0;
            }
            std::string mode = "mixed";
            std::string commitId;
            for(int i=2;i<argc;i++){
               std::string arg = argv[i];
               if(arg == "--soft")mode = "soft";
               else if(arg == "--mixed")mode = "mixed";
               else if(arg == "--hard")mode = "hard";
               else commitId = arg;
            }
            if (commitId.empty()) throw std::runtime_error("Usage: mygit reset [--soft|--mixed|--hard] <commitId>");

            std::string currentBranch = getCurrentBranch(storage);
            std::string previousCommit;
            storage->getBranchRef(currentBranch,previousCommit);

            commitService->reset(commitId,mode);
            undoService->pushUndo(currentBranch,previousCommit);
        }else if(command == "undo"){
            undoService->undo();
        }
        else {
            std::cout << "Unknown command: " << command << "\n";
            return 1;
        }
    }catch(const std::exception& e){
        std::cout << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;

}