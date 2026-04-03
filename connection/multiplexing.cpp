# include "../includes/multiplexing.hpp"
# include "../includes/parse_request.hpp"
# include "../includes/http_response.hpp"
# include <ctime>


Multiplexer::Multiplexer() {}

Multiplexer::~Multiplexer() {}

Multiplexer::Multiplexer(servers &conf_data)
{
     for (std::size_t i = 0; i < conf_data.data().size(); ++i) {
            if (conf_data.data()[i].listen_fd >= 0)
                unique_fds.insert(conf_data.data()[i].listen_fd);
        }

        if (unique_fds.empty())
            throw std::runtime_error("no listen sockets created");
        conf_data.listen_fds.assign(unique_fds.begin(), unique_fds.end());
        run_accept_loop(conf_data);
}

static void set_nonblocking_or_throw(int fd) {
    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0)
        throw std::runtime_error(std::string("fcntl(F_GETFL) failed: ") + std::strerror(errno));
    if (::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
        throw std::runtime_error(std::string("fcntl(F_SETFL) failed: ") + std::strerror(errno));
}

static void close_and_del(int epfd, int fd) {
    ::epoll_ctl(epfd, EPOLL_CTL_DEL, fd, 0);
    ::close(fd);
}


static void accept_all(int epfd, int listen_fd) {
    while (true) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = ::accept(listen_fd, reinterpret_cast<sockaddr *>(&client_addr), &client_len);
        if (client_fd < 0) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) return; // drained
            std::cerr << "accept() failed: " << std::strerror(errno) << std::endl;
            return;
        }

        try {
            set_nonblocking_or_throw(client_fd);
        } catch (const std::exception &e) {
            std::cerr << e.what() << std::endl;
            ::close(client_fd);
            continue;
        }

        epoll_event cev;
        std::memset(&cev, 0, sizeof(cev));
        cev.events = EPOLLIN | EPOLLRDHUP;
        cev.data.fd = client_fd;
        if (::epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &cev) < 0) {
            std::cerr << "epoll_ctl(ADD client) failed: " << std::strerror(errno) << std::endl;
            ::close(client_fd);
            continue;
        }
    }
}

static void send_full_response(int client_fd, const std::string &response) {
    std::size_t sent_total = 0;
    while (sent_total < response.size()) {
        ssize_t sent = ::send(client_fd, response.c_str() + sent_total, response.size() - sent_total, 0);
        if (sent > 0) {
            sent_total += static_cast<std::size_t>(sent);
            continue;
        }
        if (sent < 0 && errno == EINTR)
            continue;
        break;
    }
}

static void handle_client_io(int epfd, int client_fd, const server &ser) {
    char buffer[4096];

    while (true) {
        ssize_t n = ::recv(client_fd, buffer, sizeof(buffer), 0);
        if (n == 0) { // client closed connection
            std::cerr << "Client :" << client_fd <<  "closed connection: fd" << std::endl;
            close_and_del(epfd, client_fd);
            return;
        }
        if (n > 0) {
            std::string request_data(buffer, n);
            HttpRequestParser parser;
            std::string response;
            try {
                HttpRequest request = parser.parse(request_data);
                std::cout << "Request Data:\n" << request << std::endl;
                std::cout << "client_fd : " << client_fd << std::endl;
                HttpResponseBuilder response_builder(request, ser);

                response = response_builder.build_for_request(request, ser);
            } catch (const std::exception &e) {
                std::cerr << "Request parsing failed: " << e.what() << std::endl;
                // response = response_builder.build_bad_request(e.what());
            }
            send_full_response(client_fd, response);
            close_and_del(epfd, client_fd);
            return;
        }
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) return; // no more data now
        std::cerr << "recv() failed: " << std::strerror(errno) << std::endl;
        close_and_del(epfd, client_fd);
        return;
    }
}

void Multiplexer::run_accept_loop(const servers &conf_data) {
     int epfd = ::epoll_create1(0);
    if (epfd < 0)
        throw std::runtime_error(std::string("epoll_create1() failed: ") + std::strerror(errno));

    try {
        for (std::size_t i = 0; i < conf_data.listen_fds.size(); ++i) {
            set_nonblocking_or_throw(conf_data.listen_fds[i]);

            epoll_event ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.events = EPOLLIN;
            ev.data.fd = conf_data.listen_fds[i];
            if (::epoll_ctl(epfd, EPOLL_CTL_ADD, conf_data.listen_fds[i], &ev) < 0)
                throw std::runtime_error(std::string("epoll_ctl() failed: ") + std::strerror(errno));
        }

        while (true) {
            epoll_event events[64];
            int nfds = ::epoll_wait(epfd, events, 64, -1);
            if (nfds < 0) {
                if (errno == EINTR) continue;
                throw std::runtime_error(std::string("epoll_wait() failed: ") + std::strerror(errno));
            }

            for (int i = 0; i < nfds; ++i) {
                int fd = events[i].data.fd;
                uint32_t e = events[i].events;

                std::cout << "Event on fd: " << fd << ", events: " << e << std::endl;
                static const server *ser;


                if (e & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
                    bool is_listen = false;
                    for (std::size_t j = 0; j < conf_data.listen_fds.size(); ++j)
                        if (conf_data.listen_fds[j] == fd) { is_listen = true; break; }

                    if (!is_listen) close_and_del(epfd, fd);
                    continue;
                }

                // Determine whether this is a listen fd or a client fd
                bool is_listen = false;
                for (std::size_t j = 0; j < conf_data.listen_fds.size(); ++j)
                    if (conf_data.listen_fds[j] == fd) { is_listen = true; break; }

                if (is_listen) {
                    ser = &conf_data.get_server_by_fd(fd);
                    accept_all(epfd, fd);
                } else if (e & EPOLLIN) {
                    handle_client_io(epfd, fd, *ser);
                }
            }
        }
    } catch (...) {
        ::close(epfd);
        throw;
    }
}
