#include "MergeService.h"
#include <iostream>


MergeService::MergeService(IRepositoryStorage* storage)
    :storage(storage),workingAreaPath(storage->getWorkingAreaPath()){
        if (!workingAreaPath.empty() && workingAreaPath.back() == '/') {
        workingAreaPath.pop_back();
    }
    }

std::string MergeService::getCurrentBranch()const{
    std::string head = storage->getHead();
    std::string prefix = "ref: refs/heads/";
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        return head.substr(prefix.size());
    }
    return ""; 
}

std::string MergeService::getHeadCommitId()const{
    std::string branch = getCurrentBranch();
    if(!branch.empty()){
        std::string commitId;
        if (storage->getBranchRef(branch, commitId)) return commitId;
        return "";
    }
    return storage->getHead();
}

std::string MergeService::findLCA(const std::string& targetCommitId,const std::string& sourceCommitId)const{
    MyHashMap targetAncestors;
    std::string current = targetCommitId;
    while(!current.empty()){
        targetAncestors.put(current,"1");
        Commit* c = storage->findCommit(current);
        if (c == nullptr) break;
        current= c->getParentHash();
    }

    current = sourceCommitId;
    while(!current.empty()){
        if(targetAncestors.containsKey(current))return current;
        Commit* c = storage->findCommit(current);
        if(c == nullptr)break;
        current = c->getParentHash();
    }
    return "";
}

MyArrayList<std::string> MergeService::getChangedFiles(const std::string& commitId, const std::string& baseCommitId)const{
    MyArrayList<std::string> result;
    MyArrayList<TrackedFile> commitFiles = storage->getCommitTrackedFiles(commitId);
    MyArrayList<TrackedFile> baseFiles = storage->getCommitTrackedFiles(baseCommitId);

    commitFiles.forEach([&](const TrackedFile& cf){
        bool inBase = false;
        std::string baseHash;
        baseFiles.forEach([&](const TrackedFile& bf){
            if(bf.getPath() == cf.getPath()){
                inBase = true;
                baseHash = bf.getContentHash();
            }
        });
        if(!inBase || baseHash != cf.getContentHash()){
            result.add(cf.getPath());
        }
    });

    baseFiles.forEach([&](const TrackedFile& bf){
        bool inCommit = false;
        commitFiles.forEach([&](const TrackedFile& cf){
            if(cf.getPath() == bf.getPath())inCommit = true;
        });
        if(!inCommit)result.add(bf.getPath());
    });
    return result;
}

void MergeService::merge(const std::string& sourceBranch){
    std::string targetBranch = getCurrentBranch();
    if (targetBranch.empty()) {
        throw std::runtime_error("Cannot merge in detached HEAD state");
    }
    if (sourceBranch == targetBranch) {
        throw std::runtime_error("Cannot merge branch with itself");
    }
    if (!storage->branchExists(sourceBranch)) {
        throw std::runtime_error("Source branch not found: " + sourceBranch);
    }
    if (!storage->getStagingArea()->isEmpty()) {
        throw std::runtime_error("Please commit or clear staging before merge");
    }
    if (storage->getMergeState() != nullptr) {
        throw std::runtime_error("A merge is already in progress");
    }

    std::string targetCommitId = getHeadCommitId();
    std::string sourceCommitId;
    storage->getBranchRef(sourceBranch,sourceCommitId);

    if(targetCommitId.empty() || sourceCommitId.empty()) {
        throw std::runtime_error("Cannot merge: branch has no commits");
    }

    std::string lcaCommitId = findLCA(targetCommitId,sourceCommitId);
    if (lcaCommitId.empty()) {
        throw std::runtime_error("No common ancestor found");
    }

    MyArrayList<std::string> targetChanged = getChangedFiles(targetCommitId,lcaCommitId);
    MyArrayList<std::string> sourceChanged = getChangedFiles(sourceCommitId, lcaCommitId);

    MyArrayList<std::string> conflictFiles;
    sourceChanged.forEach([&](const std::string& path){
        bool inTarget = false;
        targetChanged.forEach([&](const std::string& tp){
            if(tp == path)inTarget = true;
        });
        if(inTarget) conflictFiles.add(path);
    });

    MyArrayList<TrackedFile> targetFiles = storage->getCommitTrackedFiles(targetCommitId);
    MyArrayList<TrackedFile> sourceFiles = storage->getCommitTrackedFiles(sourceCommitId);
    MyArrayList<TrackedFile> lcaFiles = storage->getCommitTrackedFiles(lcaCommitId);

    if(!conflictFiles.isEmpty()){
        for(int i=0;i<conflictFiles.size();i++) {
        std::string path = conflictFiles.get(i);
        std::string oursContent = storage->readCommitFileContent(targetCommitId,path);
        std::string theirsContetn = storage->readCommitFileContent(sourceCommitId,path);
        std::string conflictContent = DiffEngine::createConflictContent(oursContent,theirsContetn);
        FileManager::writeFile(workingAreaPath + "/" + path,conflictContent);
        }

        MergeState state(sourceBranch, targetBranch, lcaCommitId, MergeStatus::CONFLICTED);
        storage->setMergeState(state);

        storage->clearMergeConflicts();

        for (int i = 0; i < conflictFiles.size(); i++) {
            Conflict c(conflictFiles.get(i));
            storage->addMergeConflict(c);
        }

        storage->save();
        std::cout << "Merge conflict in " << conflictFiles.size() << " file(s). Resolve conflicts and commit.\n";
        return;
    }

    storage->getStagingArea()->clear();

    sourceChanged.forEach([&](const std::string& path){
    bool inSource = false;
        std::string sourceHash;
        sourceFiles.forEach([&](const TrackedFile& sf) {
            if (sf.getPath() == path) { inSource = true; sourceHash = sf.getContentHash(); }
    });

    if(inSource){
        std::string content = storage->readCommitFileContent(sourceCommitId, path);
        FileManager::writeFile(workingAreaPath + "/" + path, content);
        StagedChange c;
        c.path = path;
        c.changeType = ChangeType::MODIFIED;
        c.contentHash = Hasher::hashBlob(content);
        storage->getStagingArea()->addOrUpdate(c);
    }else{
        std::string absPath = workingAreaPath + "/" + path;
        if (FileManager::fileExists(absPath)) FileManager::deleteFile(absPath);
        StagedChange c;
        c.path = path;
        c.changeType = ChangeType::DELETED;
        c.contentHash = "";
        storage->getStagingArea()->addOrUpdate(c);
    }
    });
    storage->saveStaging();

    CommitService commitService(storage);
    std::string msg = "Merge branch '" + sourceBranch + "' into '" + targetBranch + "'";
    commitService.commit(msg);

    storage->clearMergeState();
    storage->save();
}

void MergeService::resolve(const std::string& filePath, ConflictResolution resolution){
    MergeState* state = storage->getMergeState();
    if (state == nullptr) {
        throw std::runtime_error("No merge in progress");
    }

    MyArrayList<Conflict> conflicts = storage->getMergeConflicts();
    bool found = false;
    for (int i = 0; i < conflicts.size(); i++) {
        if (conflicts.get(i).getFilePath() == filePath) {
            found = true;
            break;
        }
    }

    if (!found) {
        throw std::runtime_error("File is not in conflict: " + filePath);
    }

    std::string targetBranch = state->getTargetBranch();
    std::string sourceBranch = state->getSourceBranch();
    std::string targetCommitId, sourceCommitId;
    storage->getBranchRef(targetBranch, targetCommitId);
    storage->getBranchRef(sourceBranch, sourceCommitId);

    if(resolution == ConflictResolution::OURS){
        std::string content = storage->readCommitFileContent(targetCommitId, filePath);
        FileManager::writeFile(workingAreaPath + "/" + filePath, content);
    }else if(resolution == ConflictResolution::THEIRS){
        std::string content = storage->readCommitFileContent(sourceCommitId, filePath);
        FileManager::writeFile(workingAreaPath + "/" + filePath, content);
    }

    storage->updateMergeConflict(filePath, resolution);

    std::string content = FileManager::readFile(workingAreaPath + "/" + filePath);
    StagedChange c;
    c.path = filePath;
    c.changeType = ChangeType::MODIFIED;
    c.contentHash = Hasher::hashBlob(content);
    storage->getStagingArea()->addOrUpdate(c);
    storage->saveStaging();

    conflicts = storage->getMergeConflicts();
    bool allResolved = true;
    for(int i=0;i<conflicts.size();i++){
        if (conflicts.get(i).getResolution() == ConflictResolution::UNRESOLVED) {
            allResolved = false;
            break;
        }
    }

    if (allResolved) {
        MergeState newState(sourceBranch, targetBranch, state->getBaseCommitId(),
                            MergeStatus::READY_TO_COMMIT);
        storage->setMergeState(newState);
    }

    storage->save();

}