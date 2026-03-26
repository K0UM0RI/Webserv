# pragma once

# include <string>
# include <map>
# include <sstream>
# include <iostream>
# include <stdexcept>

class HttpRequest {

    public :
        std::string method;
        std::string target;
        std::string version;
        std::map<std::string, std::string> headers;
        std::string body;
        bool is_valid;
        std::string error;

        HttpRequest();
        std::string toDebugString() const;
};

std::ostream &operator<<(std::ostream &os, const HttpRequest &request);

class HttpRequestParser {

    public :
        HttpRequest parse(const std::string &Http_request) const;
        bool is_supported_method(const std::string &method) const;

    private :
        std::string trim(const std::string &value) const;

};
