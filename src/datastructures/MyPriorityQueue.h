#ifndef MYPRIORITYQUEUE_H
#define MYPRIORITYQUEUE_H

template <typename T>
class MyPriorityQueue{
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
    explicit MyPriorityQueue(int capacity=10){
        if(capacity<=0)capacity=10;
        this->capacity=capacity;
        this->currentSize=0;
        this->data= new T[capacity];
    }    

    ~MyPriorityQueue(){
        delete[]data;
    }

    MyPriorityQueue(const MyPriorityQueue&) = delete;
    MyPriorityQueue& operator=(const MyPriorityQueue&) = delete;


    void insert(const T& value){
        if(currentSize == capacity)resize();
        data[currentSize]=value;

        int index=currentSize;
        currentSize++;

        while(index !=0 && data[(index-1)/2] < data[index]){
            int parent = (index-1)/2;

            T temp = data[parent];
            data[parent]=data[index];
            data[index]=temp;

            index=parent;
        }
    }

    const T* peek()const{
        if(currentSize==0)return nullptr;
        return &data[0];
    }

    bool extractMax(T& result){
        if(currentSize==0)return false;
        T value = data[0];
        currentSize--;

        if(currentSize==0){
            result=value;
            return true;
        }
        
            int index=0;
            data[0]=data[currentSize];

            while(2*index+1 < currentSize){
                int left = 2* index +1;
                int right = 2*index +2;

                int maxIndex = left;
                if(right < currentSize && data[right]>data[left])
                    maxIndex = right;
                
                if(data[index] >= data[maxIndex])
                    break;

                T temp = data[index];
                data[index]=data[maxIndex];
                data[maxIndex]=temp;

                index=maxIndex;
            }
            result = value;
            return true;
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