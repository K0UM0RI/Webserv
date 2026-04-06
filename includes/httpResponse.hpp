#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include "config.hpp"
#include "run_server.hpp"

#include "Client.hpp"


class httpResponse{
    std::map<int, std::vector<server*> > &srv_map;
    Client &cli;

    std::string method;
    std::string target;
    std::string version;
    public:
        httpResponse(Client &Client, std::map<int, std::vector<server*> > &fd_to_server);
};


#endif