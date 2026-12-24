#include "RepositoryStorage.h"
#include "FileManager.h"
#include <stdexcept>
#include <memory>
#include <cstdint>

RepositoryStorage::RepositoryStorage(const std::string& workingAreaPath)
    :repository(workingAreaPath),
    refTable(new HashMapRefTable()),
    stagingArea(new AVLStagingArea()),
    config("","",""),
    mergeState(nullptr),
    headRef("ref: refs/heads/main")
{}

RepositoryStorage::~RepositoryStorage(){
    delete refTable;
    delete stagingArea;
    delete mergeState;
}

static std::string changeTypeToString(ChangeType t){
    if(t == ChangeType::ADDED)return "ADDED";
    else if(t == ChangeType::DELETED) return "DELETED";
    else return "MODIFIED";
}

static ChangeType stringToChangeType(const std::string& s){
    if(s == "ADDED") return ChangeType::ADDED;
    else if(s== "DELETED")return ChangeType::DELETED;
    else return ChangeType::MODIFIED;
}

static std::string mergeStatusToString(MergeStatus s){
    if(s == MergeStatus::IN_PROGRESS) return "IN_PROGRESS";
    if(s == MergeStatus::CONFLICTED) return "CONFLICTED";
    if(s == MergeStatus::READY_TO_COMMIT) return "READY_TO_COMMIT";
    return "COMPLETED";
}

static MergeStatus stringToMergeStatus(const std::string& s){
    if (s == "IN_PROGRESS") return MergeStatus::IN_PROGRESS;
    if (s == "CONFLICTED") return MergeStatus::CONFLICTED;
    if (s == "READY_TO_COMMIT") return MergeStatus::READY_TO_COMMIT;
    return MergeStatus::COMPLETED;
}

static std::string conflictResolutionToString(ConflictResolution r) {
    if (r == ConflictResolution::UNRESOLVED) return "UNRESOLVED";
    if (r == ConflictResolution::OURS) return "OURS";
    if (r == ConflictResolution::THEIRS) return "THEIRS";
    return "MANUAL";
}
static ConflictResolution stringToConflictResolution(const std::string& s) {
    if (s == "UNRESOLVED") return ConflictResolution::UNRESOLVED;
    if (s == "OURS") return ConflictResolution::OURS;
    if (s == "THEIRS") return ConflictResolution::THEIRS;
    return ConflictResolution::MANUAL;
}

std::string RepositoryStorage::myGitPath()const{
    return repository.getWorkingAreaPath() + "/.mygit";
}

std::string RepositoryStorage::commitsPath()const{
    return myGitPath() + "/commits";
}

std::string RepositoryStorage::refsPath() const {
    return myGitPath() + "/refs/heads";
}

std::string RepositoryStorage::stagingPath() const {
    return myGitPath() + "/staging";
}

std::string RepositoryStorage::headFilePath() const {
    return myGitPath() + "/HEAD";
}

std::string RepositoryStorage::configFilePath() const {
    return myGitPath() + "/config";
}

std::string RepositoryStorage::mergeStateFilePath() const {
    return myGitPath() + "/MERGE_STATE";
}

std::string RepositoryStorage::mergeConflictsFilePath() const {
    return myGitPath() + "/MERGE_CONFLICTS";
}

void RepositoryStorage::init(){
    FileManager::createDirectory(myGitPath());
    FileManager::createDirectory(commitsPath());
    FileManager::createDirectory(refsPath());
    FileManager::createDirectory(stagingPath());
    FileManager::createDirectory(myGitPath() + "/pull-requests");

    FileManager::writeFile(headFilePath(), "ref: refs/heads/main");
    FileManager::writeFile(configFilePath(), "");
    FileManager::writeFile(stagingPath() + "/index", "");
}

void RepositoryStorage::save(){
    writeConfigToDisk();
    writeHeadToDisk();
    writeStagingToDisk();
    writeMergeStateToDisk();
    writeMergeConflictsToDisk();
}

void RepositoryStorage::writeConfigToDisk(){
    std::string content;
    content+= "userName=" + config.getUserName()+"\n";
    content+= "userEmail=" + config.getUserEmail()+"\n";
    content+= "remoteUrl=" + config.getRemoteUrl()+"\n";
    FileManager::writeFile(configFilePath(),content);
}

void RepositoryStorage::readConfigFromDisk() {
    if (!FileManager::fileExists(configFilePath())) return;
    std::string content = FileManager::readFile(configFilePath());

    std::string userName, userEmail, remoteUrl;

    
    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);

        if (key == "userName") userName = value;
        else if (key == "userEmail") userEmail = value;
        else if (key == "remoteUrl") remoteUrl = value;
    }

    config = Config(userName, userEmail, remoteUrl);
}

void RepositoryStorage::writeHeadToDisk(){
    FileManager::writeFile(headFilePath(),headRef);
}

void RepositoryStorage::readHeadFromDisk() {
    if (!FileManager::fileExists(headFilePath())) return;
    headRef = FileManager::readFile(headFilePath());
    if (!headRef.empty() && headRef.back() == '\n') headRef.pop_back();
}

void RepositoryStorage::writeStagingToDisk(){
    std::string content;
    std::unique_ptr<StagingArea::Iterator> it(stagingArea->createIterator());
    while(it->hasNext()){
        StagedChange c = it->next();
        content+= c.path + "|" + changeTypeToString(c.changeType) + "|" + c.contentHash + '\n'; 
    }
    FileManager::writeFile(stagingPath()+ "/index",content);
}

void RepositoryStorage::readStagingFromDisk() {
    stagingArea->clear();
    std::string p = stagingPath() + "/index";
    if (!FileManager::fileExists(p)) return;
    std::string content = FileManager::readFile(p);

    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        if (line.empty()) continue;

        std::size_t sep1 = line.find('|');
        if (sep1 == std::string::npos) continue;
        std::size_t sep2 = line.find('|', sep1 + 1);
        if (sep2 == std::string::npos) continue;

        std::string path = line.substr(0, sep1);
        ChangeType type = stringToChangeType(line.substr(sep1 + 1, sep2 - sep1 - 1));
        std::string hash = line.substr(sep2 + 1);

        StagedChange c;
        c.path = path;
        c.changeType = type;
        c.contentHash = hash;
        stagingArea->addOrUpdate(c);
    }
}

void RepositoryStorage::writeCommitToDisk(const Commit& commit){
    std::string commitDir = commitsPath() + "/" + commit.getCommitId();
    FileManager::createDirectory(commitDir);
    std::string meta;
    meta += "commitId=" + commit.getCommitId() + "\n";
    meta += "parentHash=" + commit.getParentHash() + "\n";
    meta += "authorName=" + commit.getAuthorName() + "\n";
    meta += "authorEmail=" + commit.getAuthorEmail() + "\n";
    meta += "timestamp=" + std::to_string(commit.getTimestamp()) + "\n";
    std::string msg = commit.getMessage();
    std::string escaped;
    for(char ch: msg){
        if(ch=='\n')escaped += "\\n";
        else escaped += ch;
    }
    meta += "message=" + escaped + "\n";
    FileManager::writeFile(commitDir + "/meta",meta);
    FileManager::createDirectory(commitDir + "/files");
}

Commit RepositoryStorage::readCommitFromDisk(const std::string& commitId){
    std::string metaPath = commitsPath() + "/" + commitId + "/meta";
    std::string content = FileManager::readFile(metaPath);

    std::string commitid , parentHash, authorName,authorEmail,message;
        std::int64_t timestamp=0;

    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);

        

        if (key == "commitId") commitid = value;
        else if (key == "parentHash") parentHash = value;
        else if (key == "authorName") authorName = value;
        else if (key == "authorEmail") authorEmail = value;
        else if (key == "timestamp")timestamp = std::stoll(value);
        else if (key == "message") {
            message.clear();
            for(std::size_t i=0;i< value.size();i++){
                if(value[i] == '\\' && i+1 < value.size() && value[i+1] == 'n'){
                    message += '\n';
                    i++;
                }else{
                    message += value[i];
                }
            }
        }
    }
    return Commit(commitid,parentHash,authorName,authorEmail,timestamp,message);

}

void RepositoryStorage::writeCommitFilesToDisk(const std::string& commitId, const MyArrayList<TrackedFile>& files) {
    std::string filesPath = commitsPath() + "/" + commitId + "/files.txt";
    std::string content;
    for (int i = 0; i < files.size(); i++) {
        TrackedFile f = files.get(i);
        content += f.getPath() + "|" + (f.getIsPhysical() ? "1" : "0") + "|" +
                   f.getSourceCommitId() + "|" + f.getContentHash() + "\n";
    }
    FileManager::writeFile(filesPath, content);
}



MyArrayList<TrackedFile> RepositoryStorage::readCommitFilesFromDisk(const std::string& commitId) const{
    MyArrayList<TrackedFile> files;
    std::string path = commitsPath() + "/" + commitId + "/files.txt";
    if (!FileManager::fileExists(path)) return files;
    std::string content = FileManager::readFile(path);

    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        if (line.empty()) continue;

       
        std::size_t sep1 = line.find('|');
        if (sep1 == std::string::npos) continue;
        std::size_t sep2 = line.find('|', sep1 + 1);
        if (sep2 == std::string::npos) continue;
        std::size_t sep3 = line.find('|', sep2 + 1);
        if (sep3 == std::string::npos) continue;

        std::string filePath = line.substr(0, sep1);
        bool isPhysical = (line.substr(sep1 + 1, sep2 - sep1 - 1) == "1");
        std::string sourceCommitId = line.substr(sep2 + 1, sep3 - sep2 - 1);
        std::string contentHash = line.substr(sep3 + 1);

        TrackedFile f(filePath, contentHash, isPhysical, sourceCommitId);
        files.add(f);
    }

    return files;
}

void RepositoryStorage::writeRefToDisk(const std::string& branchName, const std::string& commitId,const std::string& parentBranch,const std::string& forkCommitId){
    std::string path = refsPath() + "/" + branchName;
    std::string content = commitId + "|" + parentBranch + "|" + forkCommitId + "\n";
    FileManager::writeFile(path,content);
}

void RepositoryStorage::readRefFromDisk(const std::string& branchName,
                                        std::string& commitId,
                                        std::string& parentBranch,
                                        std::string& forkCommitId) {
    std::string path = refsPath() + "/" + branchName;
    if (!FileManager::fileExists(path)) return;
    std::string content = FileManager::readFile(path);

    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        if (line.empty()) continue;

        std::size_t sep1 = line.find('|');
        if (sep1 == std::string::npos) continue;
        std::size_t sep2 = line.find('|', sep1 + 1);
        if (sep2 == std::string::npos) continue;

        commitId = line.substr(0, sep1);
        parentBranch = line.substr(sep1 + 1, sep2 - sep1 - 1);
        forkCommitId = line.substr(sep2 + 1);
        return;  
    }
}

void RepositoryStorage::writeMergeStateToDisk() {
    if (mergeState == nullptr) {
        if (FileManager::fileExists(mergeStateFilePath())) {
            FileManager::deleteFile(mergeStateFilePath());
        }
        return;
    }
    std::string content;
    content += "sourceBranch=" + mergeState->getSourceBranch() + "\n";
    content += "targetBranch=" + mergeState->getTargetBranch() + "\n";
    content += "baseCommitId=" + mergeState->getBaseCommitId() + "\n";
    content += "status=" + mergeStatusToString(mergeState->getStatus()) + "\n";
    FileManager::writeFile(mergeStateFilePath(), content);
}


void RepositoryStorage::readMergeStateFromDisk(){
    if (!FileManager::fileExists(mergeStateFilePath())) {
        delete mergeState;
        mergeState = nullptr;
        return;
    }
    std::string content = FileManager::readFile(mergeStateFilePath());
    std::string sourceBranch,targetBranch,baseCommitId;
    MergeStatus status = MergeStatus::IN_PROGRESS;

    std::size_t pos = 0;
    while (pos < content.size()) {
        std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);

        if (key == "sourceBranch") sourceBranch = value;
        else if (key == "targetBranch") targetBranch = value;
        else if (key == "baseCommitId") baseCommitId = value;
        else if (key == "status") status = stringToMergeStatus(value);
    }

    delete mergeState;
    mergeState= new MergeState(sourceBranch,targetBranch,baseCommitId,status);

}

void RepositoryStorage::writeMergeConflictsToDisk(){
    std::string content;
    for(int i=0;i<mergeConflicts.size();i++){
        Conflict c = mergeConflicts.get(i);
        content+= c.getFilePath() + "|" + conflictResolutionToString(c.getResolution())+"\n";
    }
    FileManager::writeFile(mergeConflictsFilePath(),content);
}

void RepositoryStorage::readMergeConflictsFromDisk(){
    mergeConflicts.clear();
    if(!FileManager::fileExists(mergeConflictsFilePath()))return;
    std::string content = FileManager::readFile(mergeConflictsFilePath());
    
    std::size_t pos=0;
    while(pos < content.size()){
         std::size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        if (line.empty()) continue;

        std::size_t sep = line.find('|');
        if (sep == std::string::npos) continue;

        std::string filePath = line.substr(0, sep);
        ConflictResolution res = stringToConflictResolution(line.substr(sep + 1));

        Conflict c(filePath);
        c.setResolution(res);
        mergeConflicts.add(c);
    }
}

void RepositoryStorage::load(){
    if(!FileManager::directoryExists(myGitPath()))return;

    readConfigFromDisk();
    readHeadFromDisk();
    readStagingFromDisk();

    if(FileManager::directoryExists(commitsPath())){
        MyArrayList<std::string> commitDirs = FileManager::listDirectory(commitsPath());
        commitDirs.forEach([this](const std::string& dirname){
            Commit c = readCommitFromDisk(dirname);
            commitTree.insert(c.getCommitId(),c);
        });
    }

    if(FileManager::directoryExists(refsPath())){
        MyArrayList<std::string> branchFiles = FileManager::listDirectory(refsPath());
        
        branchFiles.forEach([this](const std::string& branchName) {
        std::string commitId, parentBranch, forkCommitId;
        readRefFromDisk(branchName, commitId, parentBranch, forkCommitId);
        if (parentBranch.empty()) {
            refTable->set(branchName, commitId);
            branchTree.addBranch(branchName, parentBranch, forkCommitId);
        }
        });

        branchFiles.forEach([this](const std::string& branchName) {
        std::string commitId, parentBranch, forkCommitId;
        readRefFromDisk(branchName, commitId, parentBranch, forkCommitId);
        if (!parentBranch.empty()) {
            refTable->set(branchName, commitId);
            branchTree.addBranch(branchName, parentBranch, forkCommitId);
        }
        });
        

        branchFiles.forEach([this](const std::string& branchName){
            std::string commitId,parentBranch,forkCommitId;
            readRefFromDisk(branchName,commitId,parentBranch,forkCommitId);

            MyArrayList<std::string> chain;
            std::string current = commitId;
            while(!current.empty()){
                chain.add(current);
                 if (current == forkCommitId) break;
                Commit* c = commitTree.search(current);
                if (c == nullptr) break;
                current = c->getParentHash();
            }

            for(int i=chain.size()-1;i>=0;i--){
                branchTree.addCommit(branchName,chain.get(i));
            }
        });
    }

    readMergeStateFromDisk();
    readMergeConflictsFromDisk();

}

Config RepositoryStorage::getConfig()const{return config;}
void RepositoryStorage::setConfig(const Config& c) { config = c; }

std::string RepositoryStorage::getHead() const { return headRef; }
void RepositoryStorage::setHead(const std::string& h) { headRef = h; }

Commit* RepositoryStorage::findCommit(const std::string& commitId){
    return commitTree.search(commitId);
}

void RepositoryStorage::addCommit(const Commit& commit){
    commitTree.insert(commit.getCommitId(),commit);
    writeCommitToDisk(commit);
}

MyArrayList<Commit> RepositoryStorage::getAllCommits()const{
    MyArrayList<Commit> result;
    commitTree.inorderTraversal([&result](const std::string&,const Commit& c){
        result.add(c);
    });
    return result;
}

MyArrayList<std::string> RepositoryStorage::getCommitFiles(const std::string& commitId)const{
    MyArrayList<TrackedFile> files = readCommitFilesFromDisk(commitId);
    MyArrayList<std::string> result;
    for(int i=0;i<files.size();i++){
        result.add(files.get(i).getPath());
    }
    return result;

}

void RepositoryStorage::setBranchRef(const std::string& branchName, const std::string& commitId){
    refTable->set(branchName,commitId);
    const std::string* parent = branchTree.getParent(branchName);
    const std::string* fork = branchTree.getForkCommitId(branchName);
    writeRefToDisk(branchName, commitId, parent ? *parent : "",
    fork ? *fork :"");
}

bool RepositoryStorage::getBranchRef(const std::string& branchName, std::string& commitId)const{
    return refTable->get(branchName,commitId);
}

bool RepositoryStorage::branchExists(const std::string& branchName)const{
    return refTable->contains(branchName);
}

RefTable* RepositoryStorage::getRefTable()const{return refTable;}
BranchTree& RepositoryStorage::getBranchTree(){return branchTree;}

StagingArea* RepositoryStorage::getStagingArea()const{return stagingArea;}
void RepositoryStorage::saveStaging(){writeStagingToDisk();}
void RepositoryStorage::loadStaging(){readStagingFromDisk();}

void RepositoryStorage::setMergeState(const MergeState& state){
    delete mergeState;
    mergeState = new MergeState(state);
}

MergeState* RepositoryStorage::getMergeState()const{return mergeState;}

void RepositoryStorage::clearMergeState(){
    delete mergeState;
    mergeState = nullptr;
}

void RepositoryStorage::addMergeConflict(const Conflict& conflict){
    mergeConflicts.add(conflict);
}

MyArrayList<Conflict> RepositoryStorage::getMergeConflicts() const {
    return mergeConflicts;
}

void RepositoryStorage::clearMergeConflicts(){
    mergeConflicts.clear();
}

std::string RepositoryStorage::getWorkingAreaPath()const{
    return repository.getWorkingAreaPath();
}

MyArrayList<TrackedFile> RepositoryStorage::getCommitTrackedFiles(const std::string& commitId) const {
    return readCommitFilesFromDisk(commitId);
}

void RepositoryStorage::saveCommitFiles(const std::string& commitId, const MyArrayList<TrackedFile>& files){
    writeCommitFilesToDisk(commitId,files);

    for(int i=0;i<files.size();i++){
        TrackedFile f = files.get(i);
        if(f.getIsPhysical()){
            std::string src = repository.getWorkingAreaPath() + "/" + f.getPath();
            std::string dst = commitsPath() + "/" + commitId + "/files/"+ f.getPath();

            std::size_t lastSlash = dst.find_last_of('/');
            if (lastSlash != std::string::npos) {
                FileManager::createDirectory(dst.substr(0, lastSlash));
            }
            FileManager::copyFile(src,dst);        
        }
    }
}

std::string RepositoryStorage::readCommitFileContent(const std::string& commitId,const std::string& path)const{
    MyArrayList<TrackedFile> files = readCommitFilesFromDisk(commitId);
    for(int i=0;i<files.size();i++){
        TrackedFile f = files.get(i);
        if(f.getPath()== path){
            std::string sourceCommit = f.getIsPhysical() ? commitId : f.getSourceCommitId();
            std::string filePath = commitsPath() + "/" + sourceCommit + "/files/" + path;
            return FileManager::readFile(filePath);
        }
    }

    throw std::runtime_error("File not found in commit: " + path);
}

void RepositoryStorage::updateMergeConflict(const std::string& filePath,ConflictResolution resolution){
    for(int i=0;i< mergeConflicts.size();i++){
        if (mergeConflicts.get(i).getFilePath() == filePath) {
            Conflict updated = mergeConflicts.get(i);
            updated.setResolution(resolution);
            mergeConflicts.set(i, updated);
            return;
        }
    }
}