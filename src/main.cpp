#include <filesystem>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <iostream>
#include "storage/RepositoryStorage.h"
#include "view/ConsoleView.h"
#include "service/BotClient.h"
#include "service/BotService.h"

int main(int argc, char* argv[]) {
    std::string workingAreaPath = std::filesystem::current_path().string();
    RepositoryStorage storage(workingAreaPath);
    storage.load();

    const char* token = std::getenv("BOT_TOKEN");
    const char* allowed = std::getenv("ALLOWED_USERS");
    BotService* botService = nullptr;
    if (token != nullptr && allowed != nullptr) {
        BotClient* botClient = new BotClient(token, "https://tapi.bale.ai/bot");
        botService = new BotService(botClient, &storage, allowed);
        botService->start();
        std::cout << "Bot started.\n";
    } else {
        std::cout << "BOT_TOKEN or ALLOWED_USERS not set. Bot disabled.\n";
    }

    ConsoleView view(&storage,botService);
    int result = view.run(argc, argv);

    if (botService != nullptr) {
        std::cout << "Bot is running. Press Ctrl+C to stop.\n";
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
    return result;
}