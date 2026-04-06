#include "../includes/run_server.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>

run_server::run_server(servers &server) : srv(server)
{
    setup_sockets_epoll();
    taking_orders();

}

run_server::~run_server()
{
    for (std::map<std::string, int>::iterator it = _listenSockets.begin(); it != _listenSockets.end(); ++it)
    {
        if (it->second >= 0) {
            close(it->second);
        }
    }
    if (epfd >= 0)
        close(epfd);
}


int run_server::create_listen_socket(const std::string &host, long port)
{
    int sockfd = socket(AF_INET, SOCK_STREAM, 0); //INET: ipv4 SOCK_STREAM:TCP 0:default tcp protocol
    if (sockfd < 0)
        throw std::runtime_error("socket creation failed: " + std::string(strerror(errno)));
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        close(sockfd);
        throw std::runtime_error("setsockopt(SO_REUSEADDR) failed: " + std::string(strerror(errno)));
    }

    set_non_blocking(sockfd);
    
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t> (port));
    if (host == "0.0.0.0")
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    else
    {
        if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1)
        {
            close(sockfd);
            throw std::runtime_error("invalid IP address: " + host);
        }
    }

    if (bind(sockfd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
    {
        close(sockfd);
        throw std::runtime_error("bind() failed: " + std::string(strerror(errno)));
    }

    if (listen(sockfd, SOMAXCONN) < 0)
    {
        close(sockfd);
        throw std::runtime_error("listen() failed: " + std::string(strerror(errno)));
    }
    std:: cout << "new server socket " << sockfd;
    return sockfd;
}

void run_server::accept_new(int &eventfd){
    while(true){
        struct Client cli;

        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        cli.fd = ::accept(eventfd, reinterpret_cast<sockaddr *>(&client_addr), &client_len);
        cli.srv_fd = eventfd;
        if (cli.fd < 0)
        {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return; // drained
            std::cerr << "accept() failed: " << std::strerror(errno) << std::endl;
            return;
        }
        set_non_blocking(cli.fd);

        epoll_event cev;
        std::memset(&cev, 0, sizeof(cev));
        cev.events = EPOLLIN | EPOLLRDHUP;
        cev.data.fd = cli.fd;
        // if (::epoll_ctl(epfd, EPOLL_CTL_ADD, cli.fd, &cev) < 0) {
        //     std::cerr << "epoll_ctl(ADD client) failed: " << std::strerror(errno) << std::endl;
        //     ::close(cli.fd);
        //     continue;
        // }
        make_epoll(EPOLLIN | EPOLLRDHUP, cli.fd, epfd, EPOLL_CTL_ADD, "client epoll failed:");
        fd_to_client[cli.fd] = cli;
    }
}

void run_server::handle_client_io(int fd){
    Client& client = fd_to_client[fd];

    char buffer[8192];
    memset(buffer, 0, sizeof(buffer));

    ssize_t bytes_read = recv(fd, buffer, sizeof(buffer), 0);


    if (bytes_read > 0) {
        client.request_buffer.append(buffer, bytes_read);

        // if (client.request_buffer.size() > client.matched_server->max_body_size);
            
        if (client.request_buffer.find("\r\n\r\n") != std::string::npos) { //enf od request , check eof later 
            std::cout << "Fully received HTTP request from FD " << fd << std::endl;

            std::cout << client.request_buffer<< std::endl;

            httpResponse d(client, fd_to_server);
            make_epoll(EPOLLOUT | EPOLLRDHUP, fd, epfd, EPOLL_CTL_MOD, "switch epoll mode failed:");

            

        }
    } 
    else if (bytes_read == 0) { //check what flags disconnection

        std::cout << "Client on FD " << fd << " disconnected gracefully." << std::endl;
        close(fd);
        fd_to_client.erase(fd);
        epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
    } 
    else {

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return; 
        } else {
            std::cerr << "recv() error on FD " << fd << ": " << strerror(errno) << std::endl;
            close(fd);
            fd_to_client.erase(fd);
            epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
        }
    }
}

void run_server::send_response(int eventfd){
    Client &cli = fd_to_client[eventfd];

    ssize_t sent = ::send(eventfd, cli.response_buffer.c_str(), cli.response_buffer.length(), 0);
    if (sent > 0) {
        cli.response_buffer.erase(0, sent);
        
        if (cli.response_buffer.empty()) {
            cli.request_buffer.clear();
            make_epoll(EPOLLIN | EPOLLRDHUP, eventfd, epfd, EPOLL_CTL_MOD, "switch epoll mode failed:");
        }
    }

}


void run_server::taking_orders(){
    std::vector<struct epoll_event> events(64);
    while (true){
        int nfds = ::epoll_wait(epfd, &events[0], events.size(), -1);
        if (nfds == -1)
            throw std::runtime_error(std::string("epoll_wait() failed: ") + std::strerror(errno));
        
        for (int i = 0; i < nfds; ++i){
            int eventfd = events[i].data.fd;
            bool is_listen = (fd_to_server.find(eventfd) != fd_to_server.end());
            if (events[i].events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)){
                if (is_listen)
                    std::cerr << "CRITICAL: Listening socket " << eventfd << " encountered an error!" << std::endl;
                else
                    (epoll_ctl(epfd, EPOLL_CTL_DEL, eventfd, 0), close(eventfd), fd_to_client.erase(eventfd));
                continue;
            }
            if (is_listen)
                accept_new(eventfd);
            else if (events[i].events  &EPOLLIN)
                handle_client_io(eventfd);
            else if(events[i].events &EPOLLOUT)
                send_response(eventfd);
        }

        if (nfds == static_cast<int>(events.size()))
            events.resize(events.size() * 2);
        else if (nfds < static_cast<int>(events.size()) / 2 && events.size() > 128)
            events.resize(events.size() / 2);

    }
}

void run_server::setup_sockets_epoll(){

    epfd = epoll_create1(0);
    if (epfd == -1)
        throw std::runtime_error("epoll_create1 failed: " + std::string(strerror(errno)));

    for (size_t i = 0; i < srv.size(); ++i)
    {

        std::string key = srv[i].listen.host + ":" + srv[i].listen.port;
        std::map<std::string , int>::iterator it = _listenSockets.find(key); 
        if ( it != _listenSockets.end())
        {
            fd_to_server[it->second].push_back(&srv[i]);
            continue;
        }
        _listenSockets[key] =  create_listen_socket(srv[i].listen.host, std::atoi(srv[i].listen.port.c_str()));
        fd_to_server[_listenSockets[key]].push_back(&srv[i]);


        make_epoll(EPOLLIN, _listenSockets[key], epfd, EPOLL_CTL_ADD, "socket epoll failed:");
        
    }
}

