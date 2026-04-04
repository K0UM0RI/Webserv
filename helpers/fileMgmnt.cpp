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

void set_non_blocking(int &fd){
    int flag ;
    // if (flag = fcntl(fd, F_GETFL, ))
    if (fcntl(fd, F_SETFL, flag |  O_NONBLOCK) < 0) {
        close(fd);
        throw std::runtime_error("fcntl(O_NONBLOCK) failed");
    }
}

void make_epoll(uint32_t events, int fd, int epfd, int ft, std::string emsg){
    epoll_event event;
    std::memset(&event, 0, sizeof(event));
    event.events = events;
    event.data.fd = fd;
    if (::epoll_ctl(epfd, ft, fd, &event) < 0) {
        std::cerr << emsg << std::strerror(errno) << std::endl;
        ::close(fd);
    }
}