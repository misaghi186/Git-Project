#include "ConsoleView.h"
#include <iostream>
#include <stdexcept>

ConsoleView::ConsoleView(IRepositoryStorage* storage)
    : storage(storage),
      repoService(new RepositoryService(storage)),
      workspaceService(new WorkspaceService(storage)),
      commitService(new CommitService(storage)),
      branchService(new BranchService(storage)),
      mergeService(new MergeService(storage)),
      remoteService(new RemoteService(storage)),
      historyService(new HistoryService(storage)),
      undoService(new UndoService(storage,commitService))
{}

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
        if(command == "init"){
            repoService->init();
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
            commitService->add(argv[2]);
            undoService->recordOperation("add:" + std::string(argv[2]));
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
            std::string commitId = commitService->commit(message);
            undoService->recordOperation("commit:" + commitId);
            std::cout << "Committed " << commitId.substr(0, 7) << "\n";
        }else if(command == "log"){
            historyService->log();
        }else if(command == "show"){
            if (argc < 3) throw std::runtime_error("Usage: mygit show <commitId>");
            historyService->show(argv[2]);
        }else if(command == "revert"){
            if (argc < 3) throw std::runtime_error("Usage: mygit revert <commitId>");
            commitService->revert(argv[2]);
        }else if(command == "branch"){
            if(argc >= 3)branchService->branch(argv[2]);
            else branchService->branch();
        }else if(command == "checkout"){
            if (argc < 3) throw std::runtime_error("Usage: mygit checkout <name>");
            branchService->checkout(argv[2]);
        }else if(command == "tree"){
            if( argc >= 3 && std::string(argv[2]) == "--files"){
                workspaceService->fileTree();
            }else{
                branchService->branchTree();
            }
        }
        else if(command == "search"){
            if (argc < 3) throw std::runtime_error("Usage: mygit search <keyword>");
            historyService->search(argv[2]);
        }else if(command == "merge"){
            if (argc < 3) throw std::runtime_error("Usage: mygit merge <branch>");
            mergeService->merge(argv[2]);
        }else if(command == "resolve"){
            if (argc < 4) {
                throw std::runtime_error("Usage: mygit resolve <file> --ours|--theirs|--manual");
            }
            std::string filePath = argv[2];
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
        }else if(command == "pull"){
            remoteService->pull();
        }else if(command == "clone"){
            if (argc < 3) throw std::runtime_error("Usage: mygit clone <url>");
            remoteService->clone(argv[2]);
        }else if(command == "reset"){
            if (argc < 3) throw std::runtime_error("Usage: mygit reset [--soft|--hard] <commitId>");
            bool hard = false;
            std::string commitId;
            for(int i=2;i<argc;i++){
                std::string arg = argv[i];
                if (arg == "--hard") hard = true;
                else if (arg == "--soft") hard = false;
                else commitId = arg;
            }
            if (commitId.empty()) throw std::runtime_error("Usage: mygit reset [--soft|--hard] <commitId>");
            commitService->reset(commitId, hard);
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