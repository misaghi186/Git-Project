#ifndef FILETREE_H
#define FILETREE_H

#include <string>
#include <windows.h>
#include <iostream>
#include "MyArrayList.h"

class FileTree{
private:
    struct Node
    {
        std::string name;
        bool isDirectory;
        Node* firstChild;
        Node* nextSibling;

        Node(const std::string& n,bool isDir)
            :name(n),isDirectory(isDir),firstChild(nullptr),nextSibling(nullptr){}
    };

    Node* root;
    int currentSize;


    Node* findChild(Node* parent,const std::string& name)const{
        if(parent==nullptr)return nullptr;
        Node* child = parent->firstChild;
        while(child != nullptr){
            if(child->name == name)return child;
            child = child->nextSibling;
        }
        return nullptr;
    }

    Node* addChild(Node* parent, const std::string& name,bool isDir){
        Node* child = new Node(name,isDir);
        if(parent->firstChild == nullptr){
            parent->firstChild = child;
        }else{
            Node* current = parent->firstChild;
            while(current->nextSibling != nullptr){
                current = current->nextSibling;
            }
            current->nextSibling = child;
        }
        currentSize++;
        return child;
    }

    void clearNode(Node* node){
        if(node == nullptr)return;
        clearNode(node->firstChild);
        clearNode(node->nextSibling);
        delete node;
    }

    void printNode(Node* node,const std::string& prefix,bool isLast)const{
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        if(node == nullptr)return;
        std::cout << prefix;
        std::cout << (isLast ? "└── " : "├── ");
        std::cout << node->name << "\n";

        std::string newPrefix = prefix + (isLast ? "    " : "│   ");
        Node * child = node->firstChild;
        while(child != nullptr){
            printNode(child,newPrefix,child->nextSibling == nullptr);
            child = child->nextSibling;
        }
    }

public:
    FileTree():root(nullptr),currentSize(0){}

    ~FileTree(){
        clear();
    }

    void buildFromPath(const MyArrayList<std::string>& paths){
        clear();
        root = new Node(".",true);
        currentSize =1;

        paths.forEach([&](const std::string& path){
            Node* current = root;
            std::size_t pos =0;
            while(pos < path.size()){
                std::size_t end = path.find("/",pos);
                if(end == std::string::npos)end = path.size();
                std::string part = path.substr(pos,end-pos);
                pos = end+1;

                if (part.empty()) continue;

                bool isDir = (end != path.size());
                Node* child = findChild(current,part);
                if(child == nullptr){
                    child = addChild(current,part,isDir);
                }
                current = child;
            }
        });
    }

    void printTree()const{
         if (root == nullptr) return;
        std::cout << root->name << "\n";
        Node* child = root->firstChild;
        while (child != nullptr) {
            printNode(child, "", child->nextSibling == nullptr);
            child = child->nextSibling;
        }
    }

    void clear(){
        clearNode(root);
        root = nullptr;
        currentSize=0;
    }

    int size()const{return currentSize;}
    bool isEmpty()const{return currentSize == 0;}

};

#endif
