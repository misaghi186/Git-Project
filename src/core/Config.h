#ifndef CONFIG_H
#define CONFIG_H

#include <string>

class Config{
private:
    std::string userName;
    std::string userEmail;
    std::string remoteUrl;
public:
    Config(const std::string& userName, const std::string& userEmail , const std::string& remoteUrl);

    const std::string& getUserName()const;
    const std::string& getUserEmail()const;
    const std::string& getRemoteUrl()const;

};

#endif