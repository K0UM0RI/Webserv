#include "../includes/fileMgmnt.hpp"
#include <fcntl.h>
#include <cerrno>

void readWholeFile(std::string &content, std::string &config_path){
    std::ifstream file(config_path.c_str());
    if (!file.is_open())
        throw std::runtime_error("error opening file");

    std::stringstream buffer;

    buffer << file.rdbuf();
    content = buffer.str();

    file.close();
}

void readWholeFile(std::string &content, int fd){
    char buffer[4096];
    ssize_t bytes_read;

    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
        content.append(buffer, bytes_read);
    }

    if (bytes_read == -1) {
        // Handle error (e.g., check errno for EINTR or EIO)
        // Throw an exception or return what you have so far
    }
}

void close_pipe(int p[2]){
    close(p[0]);
    close(p[1]);
}

bool isDirectory(const std::string& path) {
    struct stat statbuf;
    
    if (stat(path.c_str(), &statbuf) != 0) {
        return false; 
    }
    
    return S_ISDIR(statbuf.st_mode);
}

void set_non_blocking(int &fd) {
    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0)
        throw std::runtime_error(std::string("fcntl(F_GETFL) failed: ") + std::strerror(errno));
    if (::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
        throw std::runtime_error(std::string("fcntl(F_SETFL) failed: ") + std::strerror(errno));
}


void make_epoll(uint32_t events, int fd, int epfd, int ft, const char *emsg){
    epoll_event event;
    std::memset(&event, 0, sizeof(event));
    event.events = events;
    event.data.fd = fd;
    if (epoll_ctl(epfd, ft, fd, &event) < 0) {
        std::cerr << emsg << std::strerror(errno) << std::endl;
        close(fd);
    }
}