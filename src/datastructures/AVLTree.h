#ifndef AVLTREE_H
#define AVLTREE_H

template <typename K, typename V>
class AVLTree{
private:
    struct Node
    {
        K key;
        V value;
        Node* left;
        Node* right;
        int height;

        Node(const K& k ,const V& v , Node* l=nullptr, Node* r=nullptr , int h=1 )
        :   key(k),value(v),left(l),right(r),height(h){}
    };
    
    Node* root;
    int currentSize;

    int getHeight(Node* node){
        if(node == nullptr) return 0;
        return node->height;
    }

    int getBalanceFactor(Node* node){
    if(node == nullptr) return 0;
    return getHeight(node->left) - getHeight(node->right);
    }

    void updateHeight(Node* node){
        int leftHeight = getHeight(node->left);
        int rightHeight = getHeight(node->right);

        node->height = 1 + (leftHeight > rightHeight
                        ? leftHeight : rightHeight);
    }

    Node* rotateRight(Node* y){
        Node* x = y->left;
        Node* T2 = x->right;
        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);
        return x;
    }

    Node* rotateLeft(Node* x){
        Node* y = x->right;
        Node* T2 = y->left;
        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);
        return y;
    }

    Node* rotateLeftRight(Node* node){
        node->left = rotateLeft(node->left);       
        return rotateRight(node);
    }

    Node* rotateRightLeft(Node* node){
        node->right = rotateRight(node->right);
        return rotateLeft(node); 
    }

    Node* insertNode(Node* node, const K& key, const V& value){
    if(node == nullptr){
        Node* tmp = new Node(key, value);
        currentSize++;
        return tmp;
    }

    if(node->key == key){
        node->value = value;
        return node;
    }

    if(node->key < key){
        node->right = insertNode(node->right, key, value);       
    }
    else{
        node->left = insertNode(node->left, key, value);
    }

    updateHeight(node);
        int balance = getBalanceFactor(node);
        if(balance >1){
            int childBalance = getBalanceFactor(node->left);
            if(childBalance >=0)return rotateRight(node);
            else  return rotateLeftRight(node);
        }else if(balance < -1){
            int childBalance = getBalanceFactor(node->right);
            if(childBalance <=0)return rotateLeft(node);
            else  return rotateRightLeft(node);
        }

    return node;
    }

    void clearNodes(Node* node){
        if(node == nullptr)return;
        clearNodes(node->left);
        clearNodes(node->right);
        delete node;
    }

    Node* removeNode(Node* node , const K& key){
        if(node==nullptr)
            return nullptr;

        if(key < node->key) node->left = removeNode(node->left,key);
        else if(key > node->key) node->right = removeNode(node->right,key);
        else if(key == node->key){
            if(node->left == nullptr && node->right == nullptr){
                delete node;
                currentSize--;
                return nullptr;
            }else if(node->left ==nullptr || node->right == nullptr){
                Node* child = (node->left != nullptr)
                                ? node->left
                                : node->right;
                delete node;
                currentSize--;
                return child;
            }else{
                Node* successor = node->right;
                while(successor->left != nullptr){
                    successor = successor->left;
                }
                node->key=successor->key;
                node->value=successor->value;

                node->right = removeNode(node->right,successor->key);
            }
        }
        updateHeight(node);
        int balance = getBalanceFactor(node);
        if(balance >1){
            int childBalance = getBalanceFactor(node->left);
            if(childBalance >=0)return rotateRight(node);
            else return rotateLeftRight(node);
        }else if(balance <-1){
            int childBalance = getBalanceFactor(node->right);
            if(childBalance <=0)return rotateLeft(node);
            else  return rotateRightLeft(node);
        }
        return node;
    }
    

    template <typename Func>
    void  inorder(Node* node , Func visit)const{
        if(node == nullptr) return;
        inorder(node->left,visit);
        visit(node->key,node->value);
        inorder(node->right,visit);
    }    

    

public:
    AVLTree():root(nullptr),currentSize(0){}
    ~AVLTree(){
        clear();
    }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    void insert(const K& key,const V& value){
        root = insertNode(root,key,value);
    }
    
    V* search(const K& key){
        Node* current = root;
        while(current != nullptr){
            if(key == current->key)return &current->value;
            if(key  < current->key) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }

    const V* search(const K& key) const {
    const Node* current = root;
    while (current != nullptr) {
        if (key == current->key) return &current->value;
        if (key < current->key) current = current->left;
        else current = current->right;
    }
    return nullptr;
    }

    int size()const{
        return currentSize;
    }

    bool isEmpty()const{
        return currentSize ==0;
    }

    void clear(){
        clearNodes(root);
        root=nullptr;
        currentSize=0;
    }

    void remove(const K& key){
        root = removeNode(root,key);
    }

    template <typename Func>
    void inorderTraversal(Func visit)const{
        inorder(root,visit);
    }

};

#endif