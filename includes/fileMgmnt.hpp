#ifndef FILEMGMNT_HPP
#define FILEMGMNT_HPP

#include <string>
#include <fstream>
#include <sstream>
#include <unistd.h>

void readWholeFile(std::string &content, std::string &config_path);
void readWholeFile(std::string &content, int fd);

void close_pipe(int p[2]);

#endif