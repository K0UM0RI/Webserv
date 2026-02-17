#ifndef STRINGTOOLS_HPP
#define STRINGTOOLS_HPP

#include <string>
#include <vector>
#include <sstream>
#include <cstdlib>
class stringTools{
    public:
        static bool isDelimiter(char c);
        static bool isDigits(std::string &str);
        static bool inRange(std::string &str, double s, double e);
        static bool isValidIp(std::string &ip);
        static void split(std::vector<std::string> &tokens, std::string &content);
        static void split(std::vector<std::string> &tokens, const std::string &content, char delimiter);
};

#endif