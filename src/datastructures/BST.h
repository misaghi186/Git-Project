#ifndef BST_H
#define BST_H

#include <string>

template <typename K, typename V>
class BST {
private:
    struct Node {
        K key;
        V data;
        Node* left;
        Node* right;

        Node(const K& k, const V& d, Node* l = nullptr, Node* r = nullptr)
            : key(k), data(d), left(l), right(r) {}
    };

    Node* root;
    int currentSize;

    void clearNodes(Node* node) {
        if (node == nullptr) return;
        clearNodes(node->left);
        clearNodes(node->right);
        delete node;
    }

    template <typename Func>
    void inorder(Node* node, Func visit) const {
        if (node == nullptr) return;
        inorder(node->left, visit);
        visit(node->key, node->data);
        inorder(node->right, visit);
    }

public:
    BST() : root(nullptr), currentSize(0) {}
    ~BST() { clear(); }

    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(const K& key, const V& value) {
        if (root == nullptr) {
            root = new Node(key, value);
            currentSize++;
            return true;
        }
        Node* current = root;
        Node* parent = nullptr;
        while (current != nullptr) {
            if (current->key == key) {
                current->data = value; 
                return true;
            }
            parent = current;
            if (key < current->key) current = current->left;
            else current = current->right;
        }
        Node* node = new Node(key, value);
        if (key < parent->key) parent->left = node;
        else parent->right = node;
        currentSize++;
        return true;
    }

    V* search(const K& key) {
        Node* current = root;
        while (current != nullptr) {
            if (key == current->key) return &current->data;
            if (key < current->key) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }

    const V* search(const K& key) const {
        const Node* current = root;
        while (current != nullptr) {
            if (key == current->key) return &current->data;
            if (key < current->key) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }

    int size() const { return currentSize; }
    bool isEmpty() const { return currentSize == 0; }

    void clear() {
        clearNodes(root);
        root = nullptr;
        currentSize = 0;
    }

    bool remove(const K& key) {
        Node* current = root;
        Node* parent = nullptr;
        while (current != nullptr) {
            if (current->key == key) {
                if (current->left == nullptr && current->right == nullptr) {
                    if (current == root) root = nullptr;
                    else if (parent->left == current) parent->left = nullptr;
                    else parent->right = nullptr;
                    delete current;
                    currentSize--;
                    return true;
                } else if (current->left == nullptr || current->right == nullptr) {
                    Node* child = (current->left != nullptr) ? current->left : current->right;
                    if (current == root) root = child;
                    else if (parent->left == current) parent->left = child;
                    else parent->right = child;
                    delete current;
                    currentSize--;
                    return true;
                } else {
                    Node* successor = current->right;
                    Node* successorParent = current;
                    while (successor->left != nullptr) {
                        successorParent = successor;
                        successor = successor->left;
                    }
                    current->key = successor->key;
                    current->data = successor->data;
                    if (successorParent == current) current->right = successor->right;
                    else successorParent->left = successor->right;
                    delete successor;
                    currentSize--;
                    return true;
                }
            } else if (key < current->key) {
                parent = current;
                current = current->left;
            } else {
                parent = current;
                current = current->right;
            }
        }
        return false;
    }

    template <typename Func>
    void inorderTraversal(Func visit) const {
        inorder(root, visit);
    }
};

#endif