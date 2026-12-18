#ifndef REFTABLE_H
#define REFTABLE_H

#include <string>

class RefTable {
public:
    class Iterator {
    public:
        virtual bool hasNext() const = 0;
        virtual void next(std::string& branchName, std::string& commitId) = 0;
        virtual ~Iterator() = default;
    };

    virtual void set(const std::string& branchName, const std::string& commitId) = 0;
    virtual bool get(const std::string& branchName, std::string& commitId) const = 0;
    virtual bool remove(const std::string& branchName) = 0;
    virtual bool contains(const std::string& branchName) const = 0;
    virtual bool isEmpty() const = 0;
    virtual Iterator* createIterator() const = 0;

    virtual ~RefTable() = default;
};

#endif