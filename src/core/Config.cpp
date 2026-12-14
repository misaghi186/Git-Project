#include "Config.h"

Config::Config(const std::string& userName , const std::string& userEmail , const std::string& remoteUrl):
    userName(userName),
    userEmail(userEmail),
    remoteUrl(remoteUrl)
{}

const std::string& Config::getUserName()const{
    return userName;
}

const std::string& Config::getUserEmail()const{
    return userEmail;
}

const std::string& Config::getRemoteUrl()const{
    return remoteUrl;
}