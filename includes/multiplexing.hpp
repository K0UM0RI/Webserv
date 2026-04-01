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
        Multiplexer();
        Multiplexer(servers &conf);
        ~Multiplexer();

    private :
        void run_accept_loop(const servers &conf_data);
};

