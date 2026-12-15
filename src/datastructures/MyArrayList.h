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
        T* newArr = new T[2*capacity];
        for(int i=0;i<currentSize;i++){
            newArr[i]=data[i];
        }
        delete[]data;
        data=newArr;
        capacity*=2;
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

    MyArrayList(const MyArrayList&) = delete;
    MyArrayList& operator=(const MyArrayList&) = delete;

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

    void remove(int index){
        if(index<0 || index>=currentSize) throw std::runtime_error("index out of range");
        for(int i=index;i<currentSize-1;i++){
            data[i]=data[i+1];
        }
        currentSize--;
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