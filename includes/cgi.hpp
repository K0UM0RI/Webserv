# pragma once

# include <string>
# include <map>
# include "parse_request.hpp"

class CgiHandler {
    public:
        bool is_cgi_request(const std::string &path) const;
        bool execute(const std::string &script_path,
                     const HttpRequest &request,
                     std::string &output,
                     int &exit_code) const;

    private:
        bool has_cgi_extension(const std::string &path) const;
        std::map<std::string, std::string> build_environment(const std::string &script_path,
                                                              const HttpRequest &request) const;
};
