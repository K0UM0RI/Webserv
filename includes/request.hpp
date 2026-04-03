# pragma once

# include <string>
# include <map>
# include <sstream>
# include <iostream>
# include <stdexcept>

class HttpRequest {
    private:
        bool is_supported_method(const std::string &method) const ;
        std::string trim(const std::string &value) const;
    public :
        std::string method;
        std::string target;
        std::string version;
        std::map<std::string, std::string> headers;
        std::string body;
        bool is_valid;
        std::string error;

        HttpRequest(std::string const &Http_request);
};

std::ostream &operator<<(std::ostream &os, HttpRequest const &request); //debug
