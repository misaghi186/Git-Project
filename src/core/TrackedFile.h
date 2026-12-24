#ifndef TRACKEDFILE_H
#define TRACKEDFILE_H

#include <string>

class TrackedFile {
private:
    std::string path;
    std::string contentHash;
    bool isPhysical;
    std::string sourceCommitId;

public:
    TrackedFile()
        : path(""), contentHash(""), isPhysical(false), sourceCommitId("") {}
    TrackedFile(
        const std::string& path,
        const std::string& contentHash,
        bool isPhysical,
        const std::string& sourceCommitId
    );

    const std::string& getPath() const;
    const std::string& getContentHash() const;
    bool getIsPhysical() const;
    const std::string& getSourceCommitId() const;
};

#endif