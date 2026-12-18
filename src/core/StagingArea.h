#ifndef STAGINGAREA_H
#define STAGINGAREA_H

#include <string>

enum class ChangeType { ADDED, MODIFIED, DELETED };

struct StagedChange {
    std::string path;
    ChangeType changeType;
    std::string contentHash;
};

class StagingArea {
public:
    class Iterator {
    public:
        virtual bool hasNext() const = 0;
        virtual StagedChange next() = 0;  
        virtual ~Iterator() = default;
    };

    virtual void addOrUpdate(const StagedChange& change) = 0;
    virtual bool remove(const std::string& path) = 0;
    virtual const StagedChange* find(const std::string& path) const = 0;
    virtual bool isEmpty() const = 0;
    virtual void clear() = 0;
    virtual Iterator* createIterator() const = 0;

    virtual ~StagingArea() = default;
};

#endif