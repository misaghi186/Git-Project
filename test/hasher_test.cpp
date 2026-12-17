#include <iostream>
#include "Hasher.h"

int main(){
    std::cout << Hasher::hashBlob("") << '\n';
    std::cout << Hasher::hashBlob("Hello") << '\n';

    return 0;
}