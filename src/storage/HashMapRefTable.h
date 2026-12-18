#ifndef HASHMAPREFTABLE_H
#define HASHMAPREFTABLE_H

#include "core/RefTable.h"
#include "datastructures/MyHashMap.h"

class HashMapRefTable : public RefTable{
private:
    MyHashMap map;
public:
    void set(const std::string& branchName,const std::string& commitId )override;
    bool get(const std::string& branchName, std::string& commitId) const override;
    bool remove(const std::string& branchName)override;
    bool contains(const std::string& branchName)const override;
    bool isEmpty()const override;
    RefTable::Iterator* createIterator()const override;
};

#endif