#ifndef MYSTACK_H
#define MYSTACK_H

#include "MyArrayList.h"
#include <stdexcept>

template <typename T>
class MyStack{
private:
    MyArrayList<T> data;
public:
    MyStack()=default;

    void push(const T& value){
        data.add(value);
    }

    T pop(){
        if (data.isEmpty()) {
            throw std::out_of_range("Stack is empty");
        }

        T value = data.get(data.size()-1);
        data.remove(data.size()-1);
        return value;
    }

    T peek()const{
        if (data.isEmpty()) {
            throw std::out_of_range("Stack is empty");
        }
        return data.get(data.size() - 1);
    }

    template <typename Func>
    void forEach(Func visit)const{
        for (int i = 0; i < data.size(); i++) {
        visit(data.get(i));
    }
    }

    bool isEmpty()const{
        return data.isEmpty();
    }

    int size()const{
        return data.size();
    }

    void clear(){
        data.clear();
    }

};

#endif