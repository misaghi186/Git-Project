#ifndef BST_H
#define BST_H

#include <string>
#include "core/Commit.h"


class BST{
private:
    struct Node
    {
        Commit data;
        Node* left;
        Node* right;


       Node(const Commit& c, Node* l=nullptr, Node* r=nullptr)
    : data(c), left(l), right(r) {}
    };

    void clearNodes(Node* node){
    if(node == nullptr)return;

    clearNodes(node->left);
    clearNodes(node->right);

    delete node;
    }

    Node* root;
    int currentSize;

public:
    BST(): root(nullptr),currentSize(0){}
    ~BST(){
        clear();
    }

    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(const Commit& commit){
        if(currentSize ==0){
            Node* node = new Node(commit);
            root = node;
            currentSize++;
            return true;
        }
        Node* current = root;
        Node* parent = nullptr;
        while(current != nullptr){
            if(current->data.getCommitId() == commit.getCommitId())return false;
            if(commit.getCommitId() < current->data.getCommitId()){
                parent = current;
                current = current->left;
            }
            else{
                parent = current;
                current = current->right;
            }
        }
        Node* node = new Node(commit);
        if(commit.getCommitId() < parent->data.getCommitId()){
            parent->left = node;
        }else{
            parent->right = node;
        }
        currentSize++;
        return true;
    }

    Commit* search(const std::string& commitId){
        Node* current = root;
        while(current != nullptr){
            if(commitId == current->data.getCommitId())return &current->data;
            if(commitId < current->data.getCommitId()) current = current->left;
            else current = current->right;
        }
        return nullptr;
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


    bool remove(const std::string& commitId){
        Node* current = root;
        Node* parent = nullptr;
        while(current != nullptr){
            if(current->data.getCommitId() == commitId){
                if(current->left == nullptr && current->right == nullptr){
                    if(current == root){
                        root = nullptr;
                        
                    }else if(parent->left == current){
                        parent->left = nullptr;
                    }else {
                        parent->right = nullptr;
                    }
                    delete current;
                    currentSize--;
                    return true;
                }else if(current->left == nullptr || current->right == nullptr){
                    Node* child;
                    if(current->left != nullptr)
                        child = current->left;
                    else  
                        child = current->right;

                    if(current == root){
                        root = child;
                    }else if(parent->left == current){
                        parent->left = child;
                    }else{
                        parent->right=child;
                    }
                    Node* tmp = current;
                    current=child;
                    delete tmp;
                    currentSize--;
                    return true;
                }else{
                    Node* successor = current->right;
                    Node* successorParent = current;
                    while(successor->left != nullptr){
                        successorParent = successor;
                        successor = successor->left;
                    }
                    current->data = successor->data;
                    if(successorParent == current){
                        current->right = successor->right;
                    }else{
                        successorParent->left = successor->right;
                    }
                    delete successor;
                    currentSize--;
                    return true;
                }
            }else if(commitId < current->data.getCommitId()){
                parent = current;
                current = current->left;
            }else{
                parent = current;
                current = current->right;
            }
        }
        return false;
    }
};

#endif