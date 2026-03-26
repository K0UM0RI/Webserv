#include "includes/config.hpp"
#include "includes/stringTools.hpp"
#include "includes/setup.hpp"
# include "includes/multiplexing.hpp"
#include <fstream>
#include <iostream>

int main(int argc, char *argv[]){
    try{
        std::string conf_path;
        if (argc == 1)
        {
            conf_path = "config/config.conf";
        }
        else if (argc == 2)
        {
            conf_path = argv[1];
        }
        else
        {
            std::cout << "usage : ./webserv [config_file]" << std::endl;
            return 1;
        }

        servers conf_data(conf_path);
       conf_data.printConfig();

        setup_server setup;
        setup.setup(conf_data.data());

        Multiplexer multiplexer(conf_data);
        

    }catch(std::exception &e){
        std::cout << e.what() << std::endl;
        
    }
    
}