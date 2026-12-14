#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>

class Repository{
private:
    std::string workingAreaPath;
public:
    Repository(const std::string& workingAreaPath);
    const std::string& getWorkingAreaPath()const;
};

#endif