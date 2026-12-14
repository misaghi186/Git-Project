#include "Conflict.h"

Conflict::Conflict(const std::string& filePath ):
    filePath(filePath),
    resolution(ConflictResolution::UNRESOLVED)
{}

const std::string& Conflict::getFilePath()const{
    return filePath;
}

ConflictResolution Conflict::getResolution()const{
    return resolution;
}

void Conflict::setResolution(ConflictResolution resolution){
    this->resolution = resolution;
}
