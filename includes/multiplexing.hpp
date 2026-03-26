# pragma once

#include <set>
#include <vector>
#include <sys/epoll.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include "setup.hpp"
#include "config.hpp"


class Multiplexer {

    public :
        std::set<int> unique_fds;
        std::vector<int> listen_fds;
        Multiplexer();
        Multiplexer(const servers &conf);
        ~Multiplexer();

    private :
        void run_accept_loop(const std::vector<int> &listen_fds);
};

