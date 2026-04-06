#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "config.hpp"

struct Client {
    int fd;
    int srv_fd; // matched server fd 
    std::string request_buffer;
    std::string response_buffer;
    // ... later you will add things like time_connected for timeouts!
};


#endif
