#include "BotService.h"
#include "json.hpp"
#include "service/WorkspaceService.h"
#include "service/HistoryService.h"
#include "service/RemoteService.h"
#include <iostream>
#include <sstream>
#include <chrono>

using json = nlohmann::json;

BotService::BotService(BotClient* bot, IRepositoryStorage* storage, const std::string& allowedUsers)
    : bot(bot), storage(storage), running(false), allowedUsers(allowedUsers) {}

BotService::~BotService() { stop(); }

void BotService::start() {
    running = true;
    pollingThread = std::thread([this]() { pollLoop(); });
}

void BotService::stop(){
    running = false;
    if (pollingThread.joinable()) pollingThread.join();
}

void BotService::pollLoop(){
    while(running){
        try{
            std::string response = bot->getUpdates(30);
        json parsed = json::parse(response);
        if(parsed["ok"] && !parsed["result"].empty()){
            for(auto& update : parsed["result"]){
                long updateId = update["update_id"];
                bot->setLastUpdateId(updateId);
                if(update.contains("message")){
                    auto msg = update["message"];
                    long chatId = msg["chat"]["id"];
                    std::string text = msg["text"];
                    if (!isAllowed(chatId)) {
                            bot->sendMessage(chatId, "دسترسی ندارید");
                            continue;
                    }
                    handleCommand(chatId, text);
                }
            }
        }
        }catch(const std::exception& e){
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

bool BotService::isAllowed(long chatId){
    std::stringstream ss(allowedUsers);
    std::string item;
    while(std::getline(ss,item,',')){
        if (std::to_string(chatId) == item) return true;
    }
    return false;
}

void BotService::handleCommand(long chatId, const std::string& text) {
    std::lock_guard<std::mutex> lock(storageMutex);

    try {
        if (text == "/status") {
            WorkspaceService ws(storage);
            WorkspaceService::StatusResult result = ws.status();
            std::string output = "On branch main\n";
            if (!result.untracked.isEmpty()) {
                output += "Untracked:\n";
                result.untracked.forEach([&](const std::string& f) {
                    output += "  " + f + "\n";
                });
            }
            bot->sendMessage(chatId, output);
        }
        else if (text == "/log") {
            HistoryService hs(storage);
            std::string log = hs.logToString();
            bot->sendMessage(chatId, log);
        }
        else if (text.rfind("/push ", 0) == 0) {
            std::string branch = text.substr(6);
            RemoteService rs(storage);
            rs.push();
            bot->sendMessage(chatId, "Pushed to " + branch);
        }
        else if (text.rfind("/pull ", 0) == 0) {
            std::string branch = text.substr(6);
            RemoteService rs(storage);
            rs.pull();
            bot->sendMessage(chatId, "Pulled from " + branch);
        }
    } catch (const std::exception& e) {
        bot->sendMessage(chatId, "Error: " + std::string(e.what()));
    }
}

void BotService::notifyPush(const std::string& branch,const std::string& commitId){
    std::stringstream ss(allowedUsers);
    std::string item;
    while (std::getline(ss, item, ',')) {
        long chatId = std::stol(item);
        bot->sendMessage(chatId, "Push to " + branch + ": " + commitId.substr(0, 7));
    }
}

void BotService::notifyConflict(int conflictCount) {
    std::stringstream ss(allowedUsers);
    std::string item;
    while (std::getline(ss, item, ',')) {
        long chatId = std::stol(item);
        bot->sendMessage(chatId, "Merge conflict in " + std::to_string(conflictCount) + " file(s)");
    }
}