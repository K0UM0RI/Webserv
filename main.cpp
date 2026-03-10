#include "includes/config.hpp"
#include "includes/stringTools.hpp"
#include "includes/setup.hpp"
#include <fstream>
#include <iostream>

#include <set>
#include <vector>
#include <poll.h>
#include <cerrno>
#include <cstring>


static void accept_one(int listen_fd) {
    sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    const int client_fd = ::accept(listen_fd, reinterpret_cast<sockaddr *>(&client_addr), &client_len);
    
    if (client_fd < 0) {
        if (errno == EINTR)
            return;
        std::cerr << "accept() failed: " << std::strerror(errno) << std::endl;
        return;
    }
    
    std::cout << "Connection accepted!" << std::endl;

    // Now we read data from the client
    char buffer[1024];
    int bytes_received = recv(client_fd, buffer, sizeof(buffer), 0);
    
    if (bytes_received > 0) {
        std::cout << "Received data: " << std::string(buffer, bytes_received) << std::endl;
        
        // Optionally, send a response back to the client
        const std::string response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\nHello, AL 3AZZY!";
        send(client_fd, response.c_str(), response.size(), 0);
    } else {
        std::cerr << "Error receiving data from client" << std::endl;
    }

    // Close the client socket after the communication
    ::close(client_fd);
}

// static void accept_one(int listen_fd) {
//     sockaddr_in client_addr;
//     socklen_t client_len = sizeof(client_addr);
//     const int client_fd = ::accept(listen_fd, reinterpret_cast<sockaddr *>(&client_addr), &client_len);
//     if (client_fd < 0) {
//         if (errno == EINTR)
//             return;
//         std::cerr << "accept() failed: " << std::strerror(errno) << std::endl;
//         return;
//     }
//     ::close(client_fd);
// }

static void run_accept_loop(const std::vector<int> &listen_fds) {
    std::vector<pollfd> pfds;
    pfds.reserve(listen_fds.size());

    for (std::size_t i = 0; i < listen_fds.size(); ++i) {
        pollfd p;
        p.fd = listen_fds[i];
        p.events = POLLIN;
        p.revents = 0;
        pfds.push_back(p);
    }

    while (true) {
        const int rc = ::poll(&pfds[0], pfds.size(), -1);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            throw std::runtime_error(std::string("poll() failed: ") + std::strerror(errno));
        }

        for (std::size_t i = 0; i < pfds.size(); ++i) {
            if (pfds[i].revents & POLLIN)
                accept_one(pfds[i].fd);
            pfds[i].revents = 0;
        }
    }
}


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

        std::set<int> unique_fds;
        for (std::size_t i = 0; i < conf_data.data().size(); ++i) {
            if (conf_data.data()[i].listen_fd >= 0)
                unique_fds.insert(conf_data.data()[i].listen_fd);
        }

        if (unique_fds.empty())
            throw std::runtime_error("no listen sockets created");

        std::vector<int> listen_fds(unique_fds.begin(), unique_fds.end());
        run_accept_loop(listen_fds);
    }catch(std::exception &e){
        std::cout << e.what() << std::endl;
        
    }
    
}