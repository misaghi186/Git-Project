#ifndef MYHASHMAP_H
#define MYHASHMAP_H

#include <string>


class MyHashMap{
private:
    struct Node
    {
        std::string key;
        std::string value;
        Node* next;
        Node(const std::string& k , const std::string& v , Node* n=nullptr){
            key=k;
            value=v;
            next=n;
        }
    };

    Node** buckets;
    int capacity;
    int currentSize;

    unsigned long long hashFunction(const std::string& value)const{
        unsigned long long hashValue=0;
        for(std::size_t i=0;i< value.size();i++){
            hashValue = (hashValue * 31 + value[i])% 1000000007;
        }
        return hashValue;
    }

    int getIndex(const std::string& key)const{
        long long hash = hashFunction(key);
        return hash % capacity;
    }

    double loadFactor()const{
        return double(currentSize)/capacity;
    }

    void resize(int newCapacity){
        Node** newArr = new Node*[newCapacity]{};
        int c = capacity;
        capacity = newCapacity;
        for(int i=0;i<c;i++){
            Node* current = buckets[i];
            while(current != nullptr){
                Node* tmp = current->next;
                int index = getIndex(current->key);
                current->next = newArr[index];
                newArr[index]= current;
                current = tmp;
            }
        }
        delete[]buckets;
        buckets = newArr;
    }

public:
    explicit MyHashMap(int capacity=10){
        if(capacity <=0) capacity=10;
        this->capacity = capacity;
        this->buckets = new Node*[capacity]{};
        this->currentSize=0;
    }

    ~MyHashMap(){
        for(int i=0;i<capacity;i++){
            Node* current = buckets[i];
            while(current != nullptr){
                Node* tmp = current;
                current=current->next;
                delete tmp;
            }
        }
        delete[]buckets;
    }
    
    MyHashMap(const MyHashMap&) = delete;
    MyHashMap& operator=(const MyHashMap&) = delete;

    void put(const std::string& key , const std::string& value){
        int index = getIndex(key);

        Node* current = buckets[index];
        while(current != nullptr){
            if(current->key == key){
                current->value=value;
                return;
            }
            current=current->next;
        }
        Node* node = new Node(key,value,buckets[index]);
        buckets[index]=node;
        currentSize++;
        if(loadFactor() > 0.75) resize(capacity*2);
    }

    bool get(const std::string& key , std::string& value)const{
        int index = getIndex(key);

        Node* current = buckets[index];
        while(current != nullptr){
            if(current->key == key){
                value = current->value;
                return true;
            }
            current = current->next;
        }
        return false;
    }

    bool remove(const std::string& key){
        int index = getIndex(key);

        Node* current = buckets[index];
        Node* prev = nullptr;
        while(current != nullptr){
            if(current->key == key){
                if(current == buckets[index]){
                    buckets[index] = current->next;
                }else{
                    prev->next = current->next;
                }
                delete current;
                currentSize--;
                return true;
            }
            prev = current;
            current=current->next;
        }
        return false;
    }

    bool containsKey(const std::string& key)const{
        int index = getIndex(key);

        Node* current = buckets[index];
        while(current != nullptr){
            if(current->key == key){
                return true;
            }
            current=current->next;
        }
        return false;
    }

    int size()const{
       return currentSize;
    }

    bool isEmpty()const{
        return currentSize==0;
    }

    void clear(){
        for(int i=0;i<capacity;i++){
            Node* current = buckets[i];
            while(current != nullptr){
                Node* tmp = current;
                current=current->next;
                delete tmp;
            }
            buckets[i]=nullptr;
        }
        currentSize=0;
    }


    template <typename Func>
void forEach(Func visit) const {
    for (int i = 0; i < capacity; i++) {
        Node* current = buckets[i];
        while (current != nullptr) {
            visit(current->key, current->value);
            current = current->next;
        }
    }
}

};

#endif