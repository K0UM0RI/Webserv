#include "../includes/httpResponse.hpp"

httpResponse::httpResponse(Client &Client, std::map<int, std::vector<server*> > &fd_to_server): cli(Client), srv_map(fd_to_server){
    //get method and target 
    //match target with locations
    // if (method == GET)
    // //;
    // else if (method == POST)

    std::cout << srv_map[cli.srv_fd][0]->name[0];

}