#include "RemoteService.h"
#include <iostream>

RemoteService::RemoteService(IRepositoryStorage* storage)
    :storage(storage),workingAreaPath(storage->getWorkingAreaPath()){
        if (!workingAreaPath.empty() && workingAreaPath.back() == '/') {
        workingAreaPath.pop_back();
}
}

std::string RemoteService::getCurrentBranch()const{
    std::string head = storage->getHead();
    std::string prefix = "ref: refs/heads/";
    if (head.size() > prefix.size() && head.substr(0, prefix.size()) == prefix) {
        return head.substr(prefix.size());
    }
    return "";
}

std::string RemoteService::getHeadCommitId()const{
    std::string branch = getCurrentBranch();
    if(!branch.empty()){
        std::string commitId;
        if (storage->getBranchRef(branch, commitId)) return commitId;
        return "";
    }
    return storage->getHead();
}

std::string RemoteService::getRemoteCommitId(const std::string& branchName)const{
    std::string remoteUrl = storage->getConfig().getRemoteUrl();
    std::string refPath = remoteUrl + "/.mygit/refs/heads/" + branchName;
    if (!FileManager::fileExists(refPath)) return "";
    std::string content = FileManager::readFile(refPath);
    std::size_t sep = content.find('|');
    if (sep == std::string::npos) return "";
    return content.substr(0, sep);
}

bool RemoteService::isAncestor(const std::string& ancestorId,const std::string& descendantId,const std::string& commitsBasePath)const{
    std::string current = descendantId;
    while(!current.empty()){
        if(current == ancestorId)return true;

        std::string metaPath = commitsBasePath + "/" + current + "/meta";
        if (!FileManager::fileExists(metaPath)) {
            throw std::runtime_error("Meta not found: " + metaPath);
        }
        std::string content = FileManager::readFile(metaPath);

        std::string parentHash;
        std::size_t pos =0;
        while(pos < content.size()){
            std::size_t end = content.find('\n', pos);
            if (end == std::string::npos) end = content.size();
            std::string line = content.substr(pos, end - pos);
            pos = end + 1;
            if(line.substr(0,11) == "parentHash="){
                parentHash = line.substr(11);
                break;
            }
        }
        current = parentHash;
    }
    return false;
}

void RemoteService::push(){
    std::string remoteUrl = storage->getConfig().getRemoteUrl();
    if (remoteUrl.empty()) {
        throw std::runtime_error("Remote URL not configured");
    }
    std::string remoteGitPath = remoteUrl + "/.mygit";
    if (!FileManager::directoryExists(remoteGitPath)) {
        throw std::runtime_error("Remote repository not found: " + remoteUrl);
    }

    std::string currentBranch = getCurrentBranch();
    if (currentBranch.empty()) {
        throw std::runtime_error("Cannot push in detached HEAD state");
    }

    std::string localCommitId = getHeadCommitId();
    if(localCommitId.empty()){
        throw std::runtime_error("No commits to push");
    }

    std::string remoteCommitId = getRemoteCommitId(currentBranch);
    std::string localCommitsPath = workingAreaPath + "/.mygit/commits";
    std::string remoteCommitsPath = remoteGitPath + "/commits";

    if (remoteCommitId == localCommitId) {
        std::cout << "Everything up-to-date\n";
        return;
    }

    if(!remoteCommitId.empty() && isAncestor(remoteCommitId,localCommitId,localCommitsPath)){

    }else if(!remoteCommitId.empty() && isAncestor(localCommitId,remoteCommitId,remoteCommitsPath)){
        throw std::runtime_error("Push rejected: remote has new commits");
    }else if (!remoteCommitId.empty()) {
        throw std::runtime_error("Push rejected: branches diverged");
    }

    MyArrayList<std::string> newCommits;
    std::string current = localCommitId;
    while(!current.empty() && current != remoteCommitId){
        newCommits.add(current);

        std::string metaPath = localCommitsPath + "/" + current + "/meta";
        std::string content = FileManager::readFile(metaPath);

        std::string parentHash;
        std::size_t pos = 0;
        while (pos < content.size()) {
            std::size_t end = content.find('\n', pos);
            if (end == std::string::npos) end = content.size();
            std::string line = content.substr(pos, end - pos);
            pos = end + 1;
            if (line.substr(0, 11) == "parentHash=") {
                parentHash = line.substr(11);
                break;
            }
        }
        current = parentHash;
    }

    newCommits.forEach([&](const std::string& commitId){
        copyCommitToRemote(commitId,remoteGitPath);
    });

    std::string remoteRefPath = remoteGitPath + "/refs/heads/" + currentBranch;
    std::string localRefPath = workingAreaPath + "/.mygit/refs/heads/" + currentBranch;
    std::string localRefContent = FileManager::readFile(localRefPath);

     std::size_t sep = localRefContent.find('|');
    std::string newRefContent = localCommitId + localRefContent.substr(sep);
    FileManager::writeFile(remoteRefPath, newRefContent);

    std::cout << "Pushed " << newCommits.size() << " commit(s) to " << remoteUrl << "\n";

}

void RemoteService::copyCommitToRemote(const std::string& commitId, const std::string& remoteGitPath) {
    std::string srcDir = workingAreaPath + "/.mygit/commits/" + commitId;
    for (std::size_t i = 0; i < srcDir.size(); i++) {
        if (srcDir[i] == '\\') srcDir[i] = '/';
    }
    std::string dstDir = remoteGitPath + "/commits/" + commitId;
    for (std::size_t i = 0; i < dstDir.size(); i++) {
        if (dstDir[i] == '\\') dstDir[i] = '/';
    }

    if (FileManager::directoryExists(dstDir)) return;
    FileManager::createDirectory(dstDir);

    FileManager::copyFile(srcDir + "/meta", dstDir + "/meta");
    if (FileManager::fileExists(srcDir + "/files.txt")) {
        FileManager::copyFile(srcDir + "/files.txt", dstDir + "/files.txt");
    }

    if (FileManager::directoryExists(srcDir + "/files")) {
        std::string filesDir = srcDir + "/files";
        for (std::size_t i = 0; i < filesDir.size(); i++) {
            if (filesDir[i] == '\\') filesDir[i] = '/';
        }
        MyArrayList<std::string> files = FileManager::listFilesRecursive(srcDir + "/files");
        files.forEach([&](const std::string& absPath) {
            std::string normAbs = absPath;
            for (std::size_t i = 0; i < normAbs.size(); i++) {
                if (normAbs[i] == '\\') normAbs[i] = '/';
            }
            std::string rel = normAbs.substr(filesDir.size() + 1);
            std::string dstPath = dstDir + "/files/" + rel;
            std::size_t lastSlash = dstPath.find_last_of('/');
            if (lastSlash != std::string::npos) {
                FileManager::createDirectory(dstPath.substr(0, lastSlash));
            }
            FileManager::copyFile(absPath, dstPath);
        });
    }
}

void RemoteService::pull(){
    std::string remoteUrl = storage->getConfig().getRemoteUrl();
    if (remoteUrl.empty()) {
        throw std::runtime_error("Remote URL not configured");
    }
    std::string remoteGitPath = remoteUrl + "/.mygit";
    if (!FileManager::directoryExists(remoteGitPath)) {
        throw std::runtime_error("Remote repository not found: " + remoteUrl);
    }

    std::string currentBranch = getCurrentBranch();
    if (currentBranch.empty()) {
        throw std::runtime_error("Cannot pull in detached HEAD state");
    }

    std::string localCommitId = getHeadCommitId();
    std::string remoteCommitId = getRemoteCommitId(currentBranch);

      if (remoteCommitId.empty()) {
        throw std::runtime_error("Remote branch has no commits: " + currentBranch);
    }

    if (localCommitId == remoteCommitId) {
        std::cout << "Everything up-to-date\n";
        return;
    }

    std::string localCommitsPath = workingAreaPath + "/.mygit/commits";
    std::string remoteCommitsPath = remoteGitPath + "/commits";

     if (!localCommitId.empty() && isAncestor(localCommitId, remoteCommitId, remoteCommitsPath)) {
       
    } else if (!localCommitId.empty() && isAncestor(remoteCommitId, localCommitId, localCommitsPath)) {
        throw std::runtime_error("Pull rejected: local has unpushed commits");
    } else if (!localCommitId.empty()) {
        throw std::runtime_error("Pull rejected: branches diverged");
    }

    MyArrayList<std::string> newCommits;
    std::string current = remoteCommitId;
    while (!current.empty() && current != localCommitId)
    {
        newCommits.add(current);

        std::string metaPath = remoteCommitsPath + "/" + current + "/meta";
        if (!FileManager::fileExists(metaPath)) {
    throw std::runtime_error("Remote meta not found: " + metaPath);
        }
        std::string content = FileManager::readFile(metaPath);
        std::string parentHash;
        std::size_t pos = 0;
        while (pos < content.size()) {
            std::size_t end = content.find('\n', pos);
            if (end == std::string::npos) end = content.size();
            std::string line = content.substr(pos, end - pos);
            pos = end + 1;
            if (line.substr(0, 11) == "parentHash=") {
                parentHash = line.substr(11);
                break;
            }
        }
        current = parentHash;
    }

    newCommits.forEach([&](const std::string& commitId){
        copyCommitToLocal(commitId,remoteCommitsPath);
    });

    std::string localRefPath = workingAreaPath + "/.mygit/refs/heads/" + currentBranch;
    std::string remoteRefPath = remoteGitPath + "/refs/heads/" + currentBranch;
    if (!FileManager::fileExists(remoteRefPath)) {
    throw std::runtime_error("Remote ref not found: " + remoteRefPath);
    }
    std::string remoteRefContent = FileManager::readFile(remoteRefPath);
    FileManager::writeFile(localRefPath, remoteRefContent);

    
    

    updateWorkingArea(remoteCommitId);

    
    storage->load();

    std::cout << "Pulled " << newCommits.size() << " commit(s) from " << remoteUrl << "\n";

    
}

void RemoteService::clone(const std::string& remoteUrl){
    std::string remoteGitPath = remoteUrl + "/.mygit";
    if (!FileManager::directoryExists(remoteGitPath)) {
        throw std::runtime_error("Remote repository not found: " + remoteUrl);
    }

    std::string localGitPath = workingAreaPath + "/.mygit";
    if (FileManager::directoryExists(localGitPath)) {
        throw std::runtime_error("Local repository already exists");
    }

    FileManager::copyDirectory(remoteGitPath,localGitPath);

    storage->load();
    Config c = storage->getConfig();
    Config updated(c.getUserName(),c.getUserEmail(),remoteUrl);
    storage->setConfig(updated);
    storage->save();

    std::string headCommitId = getHeadCommitId();
    if (!headCommitId.empty()) {
        updateWorkingArea(headCommitId);
    }

    std::cout << "Cloned " << remoteUrl << "\n";
}

void RemoteService::copyCommitToLocal(const std::string& commitId, const std::string& remoteGitPath) {
   
    std::string srcDir = remoteGitPath + "/commits/" + commitId;
for (std::size_t i = 0; i < srcDir.size(); i++) {
    if (srcDir[i] == '\\') srcDir[i] = '/';
}
std::string dstDir = workingAreaPath + "/.mygit/commits/" + commitId;
for (std::size_t i = 0; i < dstDir.size(); i++) {
    if (dstDir[i] == '\\') dstDir[i] = '/';
}

    if (!FileManager::fileExists(srcDir + "/meta")) {
        throw std::runtime_error("Source meta not found: " + srcDir + "/meta");
    }

    if (FileManager::directoryExists(dstDir)) return;
    FileManager::createDirectory(dstDir);

    FileManager::copyFile(srcDir + "/meta", dstDir + "/meta");
    if (FileManager::fileExists(srcDir + "/files.txt")) {
        FileManager::copyFile(srcDir + "/files.txt", dstDir + "/files.txt");
    }

    if (FileManager::directoryExists(srcDir + "/files")) {
        std::string filesDir = srcDir + "/files";
        for (std::size_t i = 0; i < filesDir.size(); i++) {
            if (filesDir[i] == '\\') filesDir[i] = '/';
        }
        MyArrayList<std::string> files = FileManager::listFilesRecursive(srcDir + "/files");
        files.forEach([&](const std::string& absPath) {
            std::string normAbs = absPath;
            for (std::size_t i = 0; i < normAbs.size(); i++) {
                if (normAbs[i] == '\\') normAbs[i] = '/';
            }
            std::string rel = normAbs.substr(filesDir.size() + 1);
            std::string dstPath = dstDir + "/files/" + rel;
            std::size_t lastSlash = dstPath.find_last_of('/');
            if (lastSlash != std::string::npos) {
                FileManager::createDirectory(dstPath.substr(0, lastSlash));
            }
            FileManager::copyFile(absPath, dstPath);
        });
    }
}

void RemoteService::updateWorkingArea(const std::string& commitId){
    MyArrayList<TrackedFile> commitFiles = storage->getCommitTrackedFiles(commitId);

     MyArrayList<std::string> workingFiles = FileManager::listFilesRecursive(workingAreaPath);
    MyArrayList<std::string> workingRelative;
    workingFiles.forEach([&](const std::string& absPath) {
        std::string rel = absPath.substr(workingAreaPath.size() + 1);
        for (std::size_t i = 0; i < rel.size(); i++) {
        if (rel[i] == '\\') rel[i] = '/';
    }
        if (rel.size() >= 7 && rel.substr(0, 7) == ".mygit/") return;
        if (rel == ".mygit") return;
        workingRelative.add(rel);
    });

    workingRelative.forEach([&](const std::string& path) {
        bool inCommit = false;
        commitFiles.forEach([&](const TrackedFile& tf) {
            if (tf.getPath() == path) inCommit = true;
        });
        if (!inCommit) {
            FileManager::deleteFile(workingAreaPath + "/" + path);
        }
    });

    
    commitFiles.forEach([&](const TrackedFile& tf) {
        std::string content = storage->readCommitFileContent(commitId, tf.getPath());
        std::string absPath = workingAreaPath + "/" + tf.getPath();
        std::size_t lastSlash = absPath.find_last_of('/');
        if (lastSlash != std::string::npos) {
            FileManager::createDirectory(absPath.substr(0, lastSlash));
        }
        FileManager::writeFile(absPath, content);
    });
}

void RemoteService::remote(const std::string& url) {
    Config c = storage->getConfig();
    Config updated(c.getUserName(), c.getUserEmail(), url);
    storage->setConfig(updated);
    try {
        storage->save();
    } catch (const std::exception& e) {
        throw std::runtime_error("Save failed: " + std::string(e.what()));
    }
    std::cout << "Remote URL set to: " << url << "\n";
}

void RemoteService::remote() {
    Config c = storage->getConfig();
    if (c.getRemoteUrl().empty()) {
        std::cout << "No remote URL configured\n";
    } else {
        std::cout << c.getRemoteUrl() << "\n";
    }
}