#include "includes/fileMgmnt.hpp"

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