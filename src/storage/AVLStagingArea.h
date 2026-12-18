#ifndef AVLSTAGINGAREA_H
#define AVLSTAGINGAREA_H

#include "core/StagingArea.h"
#include "datastructures/AVLTree.h"

class AVLStagingArea : public StagingArea{
private:
    AVLTree<std::string, StagedChange> tree;
public:
    void addOrUpdate(const StagedChange& change)override;
    bool remove(const std::string& path)override;
    const StagedChange* find(const std::string& path)const override;
    bool isEmpty()const override;
    void clear()override;
    StagingArea::Iterator* createIterator()const override;
};

#endif