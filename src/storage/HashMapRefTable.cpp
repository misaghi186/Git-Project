#include "HashMapRefTable.h"
#include "datastructures/MyArrayList.h"
#include <stdexcept>

class HashMapRefTableIterator: public RefTable::Iterator{
private:   
    struct Entry
    {
        std::string branchName;
        std::string commitId;
    };
    MyArrayList<Entry> entries;
    int index;

public: 

    HashMapRefTableIterator(const MyHashMap& map):index(0){
        map.forEach([this](const std::string& k,const std::string& v){
            Entry e;
            e.branchName = k;
            e.commitId = v;
            entries.add(e);
        });
    }

    bool hasNext()const override{
        return index < entries.size();
    }

    void next( std::string& branchName ,  std::string& commitId)override{
        if(!hasNext())throw std::out_of_range("No more elements");
        Entry e = entries.get(index);
        branchName = e.branchName;
        commitId=e.commitId;
        index++;
    }
    
};

void HashMapRefTable::set(const std::string& branchName,const std::string& commitId){
    map.put(branchName,commitId);
}

bool HashMapRefTable::get(const std::string& branchName, std::string& commitId) const {
    return map.get(branchName, commitId);
}

bool HashMapRefTable::remove(const std::string& branchName) {
    return map.remove(branchName);
}

bool HashMapRefTable::contains(const std::string& branchName) const {
    return map.containsKey(branchName);
}

bool HashMapRefTable::isEmpty() const {
    return map.isEmpty();
}


RefTable::Iterator* HashMapRefTable::createIterator()const{
    return new HashMapRefTableIterator(map);
}