#include "includes/config.hpp"
#include "includes/stringTools.hpp"
#include "includes/run_server.hpp"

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

       run_server run(conf_data);
        

    }catch(std::exception &e){
        std::cout << e.what() << std::endl;
        
    }
    
}