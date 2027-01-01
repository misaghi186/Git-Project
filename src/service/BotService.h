#ifndef BOTSERVICE_H
#define BOTSERVICE_H

#include <thread>
#include <atomic>
#include <mutex>
#include "BotClient.h"
#include "storage/IRepositoryStorage.h"

class BotService{
private:
    BotClient* bot;
    IRepositoryStorage* storage;
    std::thread pollingThread;
    std::atomic<bool> running;
    std::mutex storageMutex;
    std::string allowedUsers;

    void pollLoop();
    void handleCommand(long chatId,const std::string& text);
    bool isAllowed(long chatId);

public:
    BotService(BotClient* bot, IRepositoryStorage* storage,const std::string& allowedUsers);
    ~BotService();
    void start();
    void stop();
    void notifyPush(const std::string& branch,const std::string& commitId);
    void notifyConflict(int conflictCount);
};

#endif