# include "../includes/setup.hpp"

# include <sstream>

setup_server::setup_server() {}

setup_server::~setup_server() {
    for (std::map<std::string, int>::iterator it = _listenSockets.begin(); it != _listenSockets.end(); ++it) {
        if (it->second >= 0)
            ::close(it->second);
    }
}

void setup_server::setup(std::vector<server> &servers) {
    setup_sockets(servers);
}

static std::string make_listen_key(const std::string &host, long port) {
    std::ostringstream oss;
    oss << host << ':' << port;
    return oss.str();
}

int setup_server::create_listen_socket(const std::string &host, long port) {
    if (port < 0)
        port = 8080;
    if (port > 65535)
        throw std::runtime_error("bad listen port");

    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        throw std::runtime_error(std::string("socket() failed: ") + std::strerror(errno));

    int yes = 1;
    if (::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) {
        ::close(fd);
        throw std::runtime_error(std::string("setsockopt(SO_REUSEADDR) failed: ") + std::strerror(errno));
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<unsigned short>(port));

    if (host.empty() || host == "0.0.0.0") {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    } else {
        if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
            ::close(fd);
            throw std::runtime_error("bad listen host");
        }
    }

    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(fd);
        std::string msg = std::string("bind(") + make_listen_key(host.empty() ? std::string("0.0.0.0") : host, port) + ") failed: " + std::strerror(errno);
        if (errno == EADDRNOTAVAIL)
            msg += " (listen address not available on this machine)";
        throw std::runtime_error(msg);
    }

    if (::listen(fd, 128) < 0) {
        ::close(fd);
        throw std::runtime_error(std::string("listen() failed: ") + std::strerror(errno));
    }

    return fd;
}

void setup_server::setup_sockets(std::vector<server> &servers) {
    for (std::size_t si = 0; si < servers.size(); ++si) {
        server &srv = servers[si];

        long port = srv.listen.port;
        if (port < 0)
            port = 8080;
        srv.listen.port = port;

        const std::string key = make_listen_key(srv.listen.host, port);
        std::map<std::string, int>::iterator it = _listenSockets.find(key);
        if (it != _listenSockets.end()) {
            srv.listen_fd = it->second;
            continue;
        }

        const int fd = create_listen_socket(srv.listen.host, port);
        _listenSockets[key] = fd;
        srv.listen_fd = fd;
    }
}