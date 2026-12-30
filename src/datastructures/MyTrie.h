#ifndef MYTRIE_H
#define MYTRIE_H

#include  <string>
#include  "MyArrayList.h"

class MyTrie{
private:
    struct Node
    {
        Node* children[26];
        bool isEnd;
        MyArrayList<std::string> commitIds;
        MyArrayList<std::string> branchNames;

        Node():isEnd(false)
        {
            for(int i=0;i<26;i++) children[i]=nullptr;
        }
    };

    Node* root;
    int wordCount;

    int charIndex(char c)const
    {
        if(c>='a' && c<='z') return c-'a';
        else if(c>='A' && c<='Z') return c-'A';
        return -1;
    }

    void clearNodes(Node* node)
    {
        if(node==nullptr)return;
        for(int i=0;i<26;i++) clearNodes(node->children[i]);
        delete node;
    }

    void collectCommits(Node* node , MyArrayList<std::string>& out)const{
        if(node==nullptr)return;
        if(node->isEnd)
        {
            for (int i=0;i<node->commitIds.size();i++)
            {
                out.add(node->commitIds.get(i));
            }
        }
        for (int i=0;i<26;i++)collectCommits(node->children[i],out);
    }

    void collectBranchs(Node* node , MyArrayList<std::string>& out)const
    {
        if(node==nullptr)return;
        if(node->isEnd)
        {
            for (int i=0;i<node->branchNames.size();i++)
            {
                out.add(node->branchNames.get(i));
            }
        }
        for (int i = 0; i < 26; i++) collectBranchs(node->children[i], out);
    }

public:
    MyTrie() : root(new Node()), wordCount(0) {}
    ~MyTrie() { clearNodes(root); }

    MyTrie(const MyTrie&) = delete;
    MyTrie& operator=(const MyTrie&) = delete;

    void insertCommitWord(const std::string& word,const std::string& commitId)
    {
        if (word.empty()) return;
        Node* current = root;
        for (char c: word)
        {
            int idx = charIndex(c);
            if (idx <0)continue;
            if (current->children[idx] == nullptr) {
                current->children[idx] = new Node();
            }
            current = current->children[idx];
        }
        current->isEnd = true;
        current->commitIds.add(commitId);
        wordCount++;
    }

    void insertBranch(const std::string& branchName)
    {
        if (branchName.empty()) return;
        Node* current = root;
        for (char c: branchName)
        {
            int idx = charIndex(c);
            if (idx <0)return;
            if (current->children[idx] == nullptr)
            {
                current->children[idx] = new Node();
            }
            current = current->children[idx];
        }
        current->isEnd = true;
        current->branchNames.add(branchName);
        wordCount++;
    }

    MyArrayList<std::string> searchCommitsByPrefix(const std::string& prefix)const
    {
        MyArrayList<std::string> result;
        Node* current = root;
        for (char c: prefix)
        {
            int idx = charIndex(c);
            if (idx <0)return result;
            if (current->children[idx] == nullptr)return result;
            current = current->children[idx];
        }
        collectCommits(current,result);
        return result;
    }

    MyArrayList<std::string> searchBranchesByPrefix(const std::string& prefix) const {
        MyArrayList<std::string> result;
        Node* current = root;
        for (char c : prefix) {
            int idx = charIndex(c);
            if (idx < 0) return result;
            if (current->children[idx] == nullptr) return result;
            current = current->children[idx];
        }
        collectBranchs(current, result);
        return result;
    }

    void clear() {
        clearNodes(root);
        root = new Node();
        wordCount = 0;
    }



};


#endif