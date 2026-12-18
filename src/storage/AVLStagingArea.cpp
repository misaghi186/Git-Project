#include "AVLStagingArea.h"
#include "datastructures/MyArrayList.h"
#include <stdexcept>

class AVLStagingAreaIterator: public StagingArea::Iterator{
private:
    MyArrayList<StagedChange> entries;
    int index;

public:

    AVLStagingAreaIterator(const AVLTree<std::string,StagedChange>& tree):index(0){
        tree.inorderTraversal([this](const std::string& key,const StagedChange& s){
            (void)key;
            entries.add(s);
        });
    }

    bool hasNext()const override{
        return index < entries.size();
    }

    StagedChange next()override{
        if(!hasNext())throw std::out_of_range("No more elements");
        StagedChange c = entries.get(index);
        index++;
        return c;
    }
    
};


void AVLStagingArea::addOrUpdate(const StagedChange& change){
    tree.insert(change.path,change);
}

bool AVLStagingArea::remove(const std::string& path){
    if(tree.search(path)==nullptr)return false;
    tree.remove(path);
    return true;
}

const StagedChange* AVLStagingArea::find(const std::string& path)const{
    return tree.search(path);
}

bool AVLStagingArea::isEmpty()const{
    return tree.isEmpty();
}

void AVLStagingArea::clear(){
    tree.clear();
}

AVLStagingArea::Iterator* AVLStagingArea::createIterator()const{
    return new AVLStagingAreaIterator(tree);
}