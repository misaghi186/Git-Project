#include "Repository.h"

Repository::Repository(const std::string& workingAreaPath): workingAreaPath(workingAreaPath){}

const std::string& Repository::getWorkingAreaPath()const{
    return workingAreaPath;
}