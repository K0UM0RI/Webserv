#include "includes/fileMgmnt.hpp"

void readWholeFile(std::string &content, std::string &config_path){
    std::ifstream file(config_path.c_str());
    if (!file.is_open())
        throw std::runtime_error("error opening file");

    std::stringstream buffer;

    buffer << file.rdbuf();
    content = buffer.str();

    file.close();
}
