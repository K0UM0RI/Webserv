#ifndef RUN_SERVER_HPP
#define RUN_SERVER_HPP

#include <map>
#include <string>
#include <vector>
#include <sys/epoll.h>
#include "config.hpp"
#include "fileMgmnt.hpp"

struct Client {
    int fd;
    std::string request_buffer;
    std::string response_buffer;
    server* matched_server;
    // ... later you will add things like time_connected for timeouts!
};


class run_server{
        servers &srv;
        void setup_sockets_epoll();
        void taking_orders();
        void accept_new(int eventfd);
        void handle_client_io(int fd);
        int create_listen_socket(const std::string &host, long port);
        std::map<std::string, int> _listenSockets;

        std::map<int, std::vector<server*> > fd_to_server;

        int epfd;

        std::map<int, Client> fd_to_client;
    public:
        run_server(servers &conf);
        ~run_server();
};



#endif