#ifndef BOTCLIENT_H
#define BOTCLIENT_H

#include <string>

class BotClient{
private:
    std::string token;
    std::string baseUrl;
    long lastUpdateId;

public:
    BotClient(const std::string& token,const std::string& baseUrl);
    std::string getUpdates(int timeout = 30);
    void sendMessage(long chatId,const std::string& text);
    void setLastUpdateId(long id);
};

#endif