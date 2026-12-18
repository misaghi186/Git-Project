#ifndef MYLINKEDLIST
#define MYLINKEDLIST

#include <stdexcept>

template <typename T>
class MyLinkedList{
private:
    struct Node
    {
        T data;
        Node* next;
        Node* prev;
        Node(const T& d , Node* n = nullptr , Node* p = nullptr)
            : data(d), next(n), prev(p) {}
    };
    

    Node* head;
    Node* tail;
    int currentSize;

public:
    MyLinkedList(): head(nullptr), tail(nullptr), currentSize(0){}

    ~MyLinkedList() {
        clear();
    }

    MyLinkedList(const MyLinkedList&) = delete;
    MyLinkedList& operator=(const MyLinkedList&) = delete;

    MyLinkedList(MyLinkedList&& other) noexcept
    : head(other.head), tail(other.tail), currentSize(other.currentSize) {
    other.head = nullptr;
    other.tail = nullptr;
    other.currentSize = 0;
}

MyLinkedList& operator=(MyLinkedList&& other) noexcept {
    if (this != &other) {
        clear();  
        head = other.head;
        tail = other.tail;
        currentSize = other.currentSize;
        other.head = nullptr;
        other.tail = nullptr;
        other.currentSize = 0;
    }
    return *this;
}

    void addLast(const T& value){
        Node* node = new Node(value);
        if(head == nullptr){
            head = tail= node;
            currentSize++;
        }else{
            node->prev=tail;
            tail->next=node;
            tail=node;
            currentSize++;
        }
    }

    void addFirst(const T& value){
        Node* node = new Node(value);
        if(head == nullptr){
            head=tail=node;
            currentSize++;
        }else{
            node->next=head;
            head->prev=node;
            head=node;
            currentSize++;
        }
    }

    T getFirst()const{
        if(isEmpty())
            throw std::out_of_range("List is empty");
        return head->data;
    }

    T getLast()const{
        if(isEmpty())
            throw std::out_of_range("List is empty");
        return tail->data;
    }

    T removeFirst(){
        if(isEmpty())
            throw std::out_of_range("List is empty");
        T data = head->data;
        Node* temp = head;
        head= head->next;
        if(head != nullptr){
            head->prev=nullptr;
        }else{
            tail=nullptr;
        }
        delete temp;
        currentSize--;
        return data;
    }

    T removeLast(){
        if(isEmpty())
            throw std::out_of_range("List is empty");
        T data = tail->data;
        Node* temp = tail;
        tail = tail->prev;
        if(tail != nullptr){
            tail->next = nullptr;
        }else{
            head = nullptr;
        }
        delete temp;
        currentSize--;
        return data;
    }

   bool remove(const T& value){
    Node* current = head;

    while(current != nullptr){
        if(current->data == value){
            if(current == head){
                head = head->next;

                if(head != nullptr)
                    head->prev = nullptr;
                else
                    tail = nullptr;

            }else if(current == tail){
                tail = tail->prev;
                tail->next = nullptr;

            }else{
                current->prev->next = current->next;
                current->next->prev = current->prev;
            }

            delete current;
            currentSize--;
            return true;
        }

        current = current->next;
    }

    return false;
    }   

    bool contains(const T& value)const{
        Node* current = head;
        while(current != nullptr){
            if(current->data == value) return true;
            current = current->next;
        }
        return false;
    }

    template <typename Func>
    void forEach(Func visit) const {
    const Node* current = head;

    while(current != nullptr) {
        visit(current->data);
        current = current->next;
    }
    }

    template <typename Func>
    void forEachReverse(Func visit) const {
    const Node* current = tail;

    while(current != nullptr) {
        visit(current->data);
        current = current->prev;
    }
    }

    int size()const{
        return currentSize;
    }

    bool isEmpty()const{
        return currentSize==0;
    }

    void clear(){
    Node* current = head;

    while(current != nullptr){
        Node* temp = current->next;
        delete current;
        current = temp;
    }

    head = nullptr;
    tail = nullptr;
    currentSize = 0;
    }

};





#endif