#include "RepositoryService.h"
#include "storage/FileManager.h"
#include <stdexcept>

RepositoryService::RepositoryService(IRepositoryStorage* storage)
    :storage(storage){}

void RepositoryService::init(){
    if(isInitialized()){
        throw std::runtime_error("Repository already initialized");
    }
    storage->init();
    storage->load();
}

bool RepositoryService::isInitialized()const{
    return (FileManager::directoryExists(storage->getWorkingAreaPath()+ "/.mygit"));
}

void RepositoryService::setConfig(const std::string& userName,const std::string& userEmail , const std::string& rmeoteUrl){
    Config c(userName,userEmail,rmeoteUrl);
    storage->setConfig(c);
    storage->save();
}

Config RepositoryService::getConfig()const{
    return storage->getConfig();
}

bool RepositoryService::setConfigKey(const std::string& key, const std::string& value ){
    Config current = storage->getConfig();
    std::string userName = current.getUserName();
    std::string userEmail = current.getUserEmail();
    std::string remoteUrl = current.getRemoteUrl();

    if (key == "user.name") userName = value;
    else if (key == "user.email") userEmail = value;
    else if (key == "remote.url") remoteUrl = value;
    else return false;

    Config updated(userName,userEmail,remoteUrl);
    storage->setConfig(updated);
    storage->save();
    return true;
}

std::string RepositoryService::getConfigKey(const std::string& key) const {
    Config current = storage->getConfig();
    if (key == "user.name") return current.getUserName();
    if (key == "user.email") return current.getUserEmail();
    if (key == "remote.url") return current.getRemoteUrl();
    return "";  
}

std::string RepositoryService::getWorkingAreaPath() const {
    return storage->getWorkingAreaPath();
}