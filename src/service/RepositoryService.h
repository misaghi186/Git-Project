#ifndef REPOSITORYSERVICE_H
#define REPOSITORYSERVICE_H

#include <string>
#include "storage/IRepositoryStorage.h"
#include "core/Config.h"

class RepositoryService{
private:
    IRepositoryStorage* storage;

public:
    explicit RepositoryService(IRepositoryStorage* storage);

    void init();

    void setConfig(const std::string& userName,const std::string& userEmail, const std::string& remoteUrl );
    Config getConfig()const;

    bool setConfigKey(const std::string& key,const std::string& value);
    std::string getConfigKey(const std::string& key)const;

    bool isInitialized() const;

    std::string getWorkingAreaPath()const;
};

#endif