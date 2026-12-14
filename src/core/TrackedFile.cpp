#include "TrackedFile.h"

TrackedFile::TrackedFile(
    const std::string& path,
    const std::string& contentHash,
    bool isPhysical,
    const std::string& sourceCommitId
)
    : path(path),
      contentHash(contentHash),
      isPhysical(isPhysical),
      sourceCommitId(isPhysical ? "" : sourceCommitId)
{}

const std::string& TrackedFile::getPath() const {
    return path;
}

const std::string& TrackedFile::getContentHash() const {
    return contentHash;
}

bool TrackedFile::getIsPhysical() const {
    return isPhysical;
}

const std::string& TrackedFile::getSourceCommitId() const {
    return sourceCommitId;
}