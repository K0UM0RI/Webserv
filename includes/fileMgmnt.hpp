#ifndef FILEMGMNT_HPP
#define FILEMGMNT_HPP

#include <string>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/epoll.h>
#include <iostream>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>

void readWholeFile(std::string &content, std::string &config_path);
void readWholeFile(std::string &content, int fd);

bool isDirectory(const std::string& path);

void close_pipe(int p[2]);

void set_non_blocking(int &fd);

void make_epoll(uint32_t events, int fd, int epfd, int ft, std::string emsg);

#endif