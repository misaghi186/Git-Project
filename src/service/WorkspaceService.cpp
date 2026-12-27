#include "WorkspaceService.h"
#include "storage/FileManager.h"
#include "algorithms/Hasher.h"
#include "datastructures/FileTree.h"
#include <stdexcept>
#include <memory>

WorkspaceService::WorkspaceService(IRepositoryStorage* storage)
    :storage(storage),workingAreaPath(storage->getWorkingAreaPath()){
        if(!workingAreaPath.empty() && workingAreaPath.back()=='/'){
            workingAreaPath.pop_back();
        }
    }

MyArrayList<std::string> WorkspaceService::getWorkingAreaFiles()const{
    MyArrayList<std::string> result;
    MyArrayList<std::string> all = FileManager::listFilesRecursive(workingAreaPath);
    all.forEach([&result,this](const std::string& absPath){
        std::string rel= absPath.substr(workingAreaPath.size()+1);
        for (std::size_t i = 0; i < rel.size(); i++) {
            if (rel[i] == '\\') rel[i] = '/';
        }
        if(rel.size() >=7 && rel.substr(0,7) == ".mygit/")return;
        if(rel == ".mygit")return;
        result.add(rel);
    });
    return result;
}

std::string WorkspaceService::getCurrentBranch()const{
    std::string head = storage->getHead();

    const std::string prefix= "ref: refs/heads/";
    if(head.size() > prefix.size() && head.substr(0,prefix.size())== prefix){
        return head.substr(prefix.size());
    } 
    return "";
}

std::string WorkspaceService::getHeadCommitId()const{
    std::string branch = getCurrentBranch();
    if (!branch.empty()) {
        std::string commitId;
    if(storage->getBranchRef(branch,commitId))return commitId;
    return "";
    }
    return storage->getHead();
}

MyArrayList<std::string> WorkspaceService::getHeadFiles()const{
    std::string headCommitId = getHeadCommitId();
    if (headCommitId.empty()) return MyArrayList<std::string>(); 
    return storage->getCommitFiles(headCommitId);
}

MyArrayList<StagedChange> WorkspaceService::getStagedChanges() const {
    MyArrayList<StagedChange> result;
    std::unique_ptr<StagingArea::Iterator> it(storage->getStagingArea()->createIterator());
    while (it->hasNext()) {
        result.add(it->next());
    }
    return result;
}

WorkspaceService::StatusResult WorkspaceService::status()const{
    StatusResult result;

    MyArrayList<std::string> workingFiles = getWorkingAreaFiles();
    MyArrayList<std::string> headFiles = getHeadFiles();
    MyArrayList<StagedChange> staged = getStagedChanges();

    staged.forEach([&result](const StagedChange& c){
        if(c.changeType == ChangeType::ADDED)result.stagedAdded.add(c.path);
        else if(c.changeType == ChangeType::MODIFIED)result.stagedModified.add(c.path);
        else if(c.changeType == ChangeType::DELETED)result.stagedDeleted.add(c.path);
    });

    std::string headCommitId= getHeadCommitId();
    MyArrayList <TrackedFile> headTrackedFiles;
    if(!headCommitId.empty()){
        headTrackedFiles = storage->getCommitTrackedFiles(headCommitId);
    }

    workingFiles.forEach([&](const std::string& path){
        bool inStaging = false;
        staged.forEach([&](const StagedChange& c){
            if(c.path == path)inStaging=true;
        });
        if(inStaging)return;

        bool inHead = false;
        headFiles.forEach([&](const std::string& h){
            if(h==path)inHead=true;
        });
        if(!inHead){
            result.untracked.add(path);
        }
    });

    headTrackedFiles.forEach([&](const TrackedFile& tf){
        bool inStaging = false;
        staged.forEach([&](const StagedChange& c){
            if(c.path == tf.getPath())inStaging=true;
        });
        if(inStaging)return;

         bool inWorking = false;
        workingFiles.forEach([&](const std::string& w) {
            if (w == tf.getPath()) inWorking = true;
        });
        if(!inWorking)return;

        std::string content = FileManager::readFile(workingAreaPath + "/" + tf.getPath());
        std::string curretnHash = Hasher::hashBlob(content);
        if(curretnHash != tf.getContentHash()){
            result.modifiedNotStaged.add(tf.getPath());
        }
    });

    headFiles.forEach([&](const std::string& path){
          bool inStagingAsDeleted = false;
        staged.forEach([&](const StagedChange& c) {
            if (c.path == path && c.changeType == ChangeType::DELETED) inStagingAsDeleted = true;
        });
        if (inStagingAsDeleted) return;

        bool inWorking = false;
        workingFiles.forEach([&](const std::string& w) {
            if (w == path) inWorking = true;
        });
        if(!inWorking){
            result.deletedNotStaged.add(path);
        }

    });

    return result;

}

MyArrayList<std::string> WorkspaceService::lsFiles()const{
    return getHeadFiles();
}

void WorkspaceService::fileTree(){
    MyArrayList<std::string> files = getWorkingAreaFiles();
    FileTree tree;
    tree.buildFromPath(files);
    tree.printTree();
}

void WorkspaceService::fileTree(const std::string& path){
    std::string fullPath = workingAreaPath + "/" + path;
    MyArrayList<std::string> files = FileManager::listFilesRecursive(fullPath);
    MyArrayList<std::string> relative;
    files.forEach([&](const std::string& absPath){
        std::string rel = absPath.substr(fullPath.size()+1);
        for(std::size_t i=0;i<rel.size();i++){
            if(rel[i] == '\\') rel[i] = '/';
        }
        relative.add(rel);
    });
    FileTree tree;
    tree.buildFromPath(relative);
    tree.printTree();
}