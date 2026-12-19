#ifndef MYARRAYLIST_H
#define MYARRAYLIST_H

#include <stdexcept>

template <typename T>
class MyArrayList{
private:
    T* data;
    int capacity;
    int currentSize;

    void resize(){
        int newCapacity = (capacity==0)? 10 : capacity*2;
        T* newArr = new T[newCapacity];
        for(int i=0;i<currentSize;i++){
            newArr[i]=data[i];
        }
        delete[]data;
        data=newArr;
        capacity=newCapacity;
    }
public:
    explicit MyArrayList(int capacity=10){
        if(capacity <= 0)capacity=10;
        this->capacity=capacity;
        this->currentSize=0;
        this->data = new T[capacity];
    }
    ~MyArrayList(){
        delete[]data;
    }

    MyArrayList(const MyArrayList& other)
    : capacity(other.capacity), currentSize(other.currentSize) {
    data = new T[capacity];
    for (int i = 0; i < currentSize; i++) {
        data[i] = other.data[i];
    }
}

MyArrayList& operator=(const MyArrayList& other) {
    if (this != &other) {
        delete[] data;
        capacity = other.capacity;
        currentSize = other.currentSize;
        data = new T[capacity];
        for (int i = 0; i < currentSize; i++) {
            data[i] = other.data[i];
        }
    }
    return *this;
}


    MyArrayList(MyArrayList&& other) noexcept
    : data(other.data), capacity(other.capacity), currentSize(other.currentSize) {
    other.data = nullptr;
    other.capacity = 0;
    other.currentSize = 0;
}

MyArrayList& operator=(MyArrayList&& other) noexcept {
    if (this != &other) {
        delete[] data;
        data = other.data;
        capacity = other.capacity;
        currentSize = other.currentSize;
        other.data = nullptr;
        other.capacity = 0;
        other.currentSize = 0;
    }
    return *this;
}

    void add(const T& value){
        if(currentSize == capacity) resize();
        data[currentSize++]=value;
    }

    T get(int index)const{
        if(index<0 || index>=currentSize) throw std::out_of_range("index out of range");
        return data[index];
    }

    void set(int index , const T& value){
        if(index<0 || index>=currentSize) throw std::out_of_range("index out of range");
        data[index]=value;
    }

    void remove(int index) {
    if (index < 0 || index >= currentSize)
        throw std::out_of_range("index out of range");
    for (int i = index; i < currentSize - 1; i++) {
        data[i] = data[i + 1];
    }
    currentSize--;
}

template <typename Func>
void forEach(Func visit) const {
    for (int i = 0; i < currentSize; i++) {
        visit(data[i]);
    }
}

    int size()const{
        return currentSize;
    }

    bool isEmpty()const{
        return currentSize==0;
    }

    void clear(){
        currentSize=0;
    }
};

#endif