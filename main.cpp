#include "config.hpp"
#include "stringTools.hpp"
#include <fstream>
#include <iostream>




int main(){
    try{
        servers conf_data("config.conf");
    }catch(std::exception &e){
        std::cout << e.what() << std::endl;
    }
}