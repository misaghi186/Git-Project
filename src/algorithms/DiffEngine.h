#ifndef DIFFENGINE_H
#define DIFFENGINE_H

#include <string>

class DiffEngine{
public:
    static std::string createConflictContent(
        const std::string& ours,
        const std::string& theirs
    );
};

#endif