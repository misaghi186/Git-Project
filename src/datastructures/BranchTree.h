#ifndef BRANCHTREE_H
#define BRANCHTREE_H

#include <string>
#include <iostream>
#include "MyLinkedList.h"

class BranchTree{
private:
    struct Node
    {
        std::string name;
        std::string parentBranch;
        std::string forkCommitId;
        MyLinkedList<std::string> commits;

        Node* parent;
        Node* firstChild;
        Node* nextSibling;

        Node(const std::string& n , const std::string& p,
            const std::string& f ):
            name(n),parentBranch(p),forkCommitId(f),
            parent(nullptr),firstChild(nullptr),nextSibling(nullptr){}
    };
        Node* root;
        int currentSize;


    Node* find(Node* node,const std::string& value)const{
        if(node == nullptr)return nullptr;
        if(node->name == value)return node;

        Node* res = find(node->firstChild,value);
        if(res != nullptr)return res;

        return find(node->nextSibling,value);

    }

    void clearNodes(Node* node){
        if(node==nullptr)return;
        clearNodes(node->firstChild);
        clearNodes(node->nextSibling);
        delete node;
    }

void printNode(Node* node, const std::string& prefix, bool isLast, const std::string& currentBranch) const {
    if (node == nullptr) return;
    std::cout << prefix;
    std::cout << (isLast ? "└── " : "├── ");
    std::cout << node->name;
    if (node->name == currentBranch) std::cout << " *";
    if (!node->forkCommitId.empty()) {
        std::cout << " (fork: " << node->forkCommitId.substr(0, 7) << ")";
    }
    std::cout << "\n";

    std::string newPrefix = prefix + (isLast ? "    " : "│   ");
    Node* child = node->firstChild;
    while (child != nullptr) {
        printNode(child, newPrefix, child->nextSibling == nullptr, currentBranch);
        child = child->nextSibling;
    }
}

public:
    BranchTree():root(nullptr),currentSize(0){}
    ~BranchTree(){
        clear();
    }

    BranchTree(const BranchTree&) = delete;
    BranchTree& operator=(const BranchTree&) = delete;

    bool addBranch(const std::string& name,
            const std::string& parentBranch,
            const std::string& forkCommitId){
                if(name.empty())return false;
                if(currentSize ==0){
                    if(!parentBranch.empty())return false;
                    Node* node = new Node(name,parentBranch,forkCommitId);
                    root=node;
                    currentSize++;
                    return true;
                }
                Node* parent = find(root,parentBranch);
                if(parent == nullptr)return false;
                if(find(root,name) != nullptr)return false;
                Node* child = new Node(name,parentBranch,forkCommitId);
                child->parent=parent;
                if(parent->firstChild == nullptr){
                    parent->firstChild=child;
                }else{
                    Node* current = parent->firstChild;
                    while(current->nextSibling != nullptr){
                        current = current->nextSibling;
                    }
                    current->nextSibling=child;
                }
                currentSize++;
                return true;
        }
        
    bool addCommit(const std::string& branchName,const std::string& commitId){
        if(commitId.empty())return false;
        Node* res = find(root,branchName);
        if(res==nullptr)return false;
        res->commits.addLast(commitId);
        return true;
    }
    
    const MyLinkedList<std::string>* getCommits(const std::string& branchName)const{
        Node* res = find(root,branchName);
        if(res==nullptr)return nullptr;
        return &res->commits;
    }

    const std::string* getParent(const std::string& branchName)const{
        Node* res=find(root,branchName);
        if(res==nullptr)return nullptr;
        return &res->parentBranch;
    }

    const std::string* getForkCommitId(const std::string& branchName)const{
        Node* res=find(root,branchName);
        if(res==nullptr)return nullptr;
        return &res->forkCommitId;
    }

    void printTree(const std::string& currentBranch)const{
        if (root == nullptr) return;
        std::cout << root->name;
        if (root->name == currentBranch) std::cout << " *";
        std::cout << "\n";
        Node* child = root->firstChild;
        while (child != nullptr) {
        printNode(child, "", child->nextSibling == nullptr, currentBranch);
        child = child->nextSibling;
    }
    }

    int size()const{
        return currentSize;
    }

    bool isEmpty()const{
        return currentSize==0;
    }

    void clear(){
        clearNodes(root);
        root=nullptr;
        currentSize=0;
    }
    
};

#endif