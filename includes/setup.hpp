# pragma once 

# include <sys/socket.h>
# include <netinet/in.h>
# include <unistd.h>
# include <arpa/inet.h>
# include <cerrno>
# include <cstring>
# include <map>
# include <stdexcept>
# include <string>
# include "config.hpp"


class setup_server{
    public:
        setup_server();
        ~setup_server();
        void setup(std::vector<server> &servers);
    private: 
        void setup_sockets(std::vector<server> &servers);
        int create_listen_socket(const std::string &host, long port);
        std::string generate_key(const std::string &host, long port); // for duplicate

        std::map<std::string, int> _listenSockets; // key: host:port
};