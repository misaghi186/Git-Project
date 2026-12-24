#ifndef CONFLICT_H
#define CONFLICT_H

#include <string>

enum class ConflictResolution{
    UNRESOLVED,
    OURS,
    THEIRS,
    MANUAL
};

class Conflict{
private:
    std::string filePath;
    ConflictResolution resolution;
public:
    Conflict() : filePath(""), resolution(ConflictResolution::UNRESOLVED) {}
    Conflict(const std::string& filePath );

    const std::string& getFilePath()const;
    ConflictResolution getResolution()const;

    void setResolution(ConflictResolution resolution);

};


#endif