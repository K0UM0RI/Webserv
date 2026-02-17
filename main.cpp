#include "includes/config.hpp"
#include "includes/stringTools.hpp"
#include <fstream>
#include <iostream>




int main(int argc, char *argv[]){
    try{
        if (argc == 1)
        {
            servers conf_data("config/config.conf");
            conf_data.printConfig();
        }
        else if (argc == 2)
        {
            servers conf_data(argv[1]);
            conf_data.printConfig();
        }
        else
            std::cout << "usage : ./wserv [config_file]" << std::endl;
    }catch(std::exception &e){
        std::cout << e.what() << std::endl;
    }
    
}