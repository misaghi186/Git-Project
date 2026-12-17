#include "DiffEngine.h"

std::string DiffEngine::createConflictContent(const std::string& ours, const std::string& theirs){
    std::string result = "<<<<<<< ours\n";
    result += ours;

    if(ours.empty() || ours.back() != '\n'){
        result += '\n';
    }

    result += "=======\n";
    result += theirs;

    if(theirs.empty() || theirs.back() != '\n'){
        result += '\n';
    }

    result += ">>>>>>> theirs";

    return result;
}