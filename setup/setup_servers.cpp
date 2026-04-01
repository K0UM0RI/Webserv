# include "../includes/setup.hpp"

# include <sstream>


setup_server::setup_server(){}

setup_server::~setup_server()
{
    for (std::map<std::string, int>::iterator it = _listenSockets.begin(); it != _listenSockets.end() ; ++it)
        close(it->second);
}

std::string setup_server::generate_key(const std::string &host, long port)
{
    std::stringstream os;

    os << host << ":" << port;
    return os.str();
}

void setup_server::setup(std::vector<server> &servers)
{
    setup_sockets(servers);
}

int setup_server::create_listen_socket(const std::string &host, long port)
{
    if (port > 65535 || port < 0)
        throw std::runtime_error("invalid port number");
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
        throw std::runtime_error("socket creation failed: " + std::string(strerror(errno)));
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        close(sockfd);
        throw std::runtime_error("setsockopt(SO_REUSEADDR) failed: " + std::string(strerror(errno)));
    }

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t> (port));
    if (host.empty() || host == "0.0.0.0")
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
    
    return sockfd;
}


void setup_server::setup_sockets(std::vector<server> &servers)
{
    for (size_t i = 0; i < servers.size(); ++i)
    {
        server &srv = servers[i];

        if (srv.listen.port == -1)
            throw std::runtime_error("error , do it later ..."); // make sure to showe better message 
        std::string key = generate_key(srv.listen.host, srv.listen.port);
        std::map<std::string , int>::iterator it = _listenSockets.find(key); 
        if ( it != _listenSockets.end())
        {
            srv.listen_fd = it->second;
            continue;
        }
        _listenSockets[key] =  create_listen_socket(srv.listen.host, srv.listen.port);
        srv.listen_fd = _listenSockets[key];
        
    }
}



