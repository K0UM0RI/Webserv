#include "config.hpp"

servers::server::location::location(const std::string &path
                                    , const std::string &root
                                    , const std::string &index){
    this->path = path;
    this->root = root;
    this->index = index;
}

servers::server::server(const unsigned int &id){

    this->id = id;

    listen.host = "0.0.0.0";
    listen.port = 8080;

    name.push_back("");

    root = "";

    index.push_back("index.html");

}

servers::servers(std::string config_path){
    configParser::parse_config(ser, config_path);
}
