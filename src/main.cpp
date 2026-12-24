#include <filesystem>
#include "storage/RepositoryStorage.h"
#include "view/ConsoleView.h"

int main(int argc,char* argv[]){
    std::string workingAreaPath = std::filesystem::current_path().string();
    RepositoryStorage storage(workingAreaPath);
    storage.load();
    ConsoleView view(&storage);
    return view.run(argc, argv);
}