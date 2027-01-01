#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"
#include "service/CommitService.h"
#include "service/BranchService.h"
#include "service/MergeService.h"
#include "service/RemoteService.h"
#include "service/HistoryService.h"
#include "service/UndoService.h"
#include "service/BotService.h"

class ConsoleView{
    IRepositoryStorage* storage;
    BotService* botService;
    RepositoryService* repoService;
    WorkspaceService* workspaceService;
    CommitService* commitService;
    BranchService* branchService;
    MergeService* mergeService;
    RemoteService* remoteService;
    HistoryService* historyService;
    UndoService* undoService;
    std::string currentDir;
public:
    ConsoleView(IRepositoryStorage* storage,BotService* botService);
    ~ConsoleView();

    int run(int argc,char* argv[]);
};


#endif