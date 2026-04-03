# pragma once

# include <string>
# include <map>
# include "request.hpp"

class CgiHandler {
    public:
        std::string output;
        CgiHandler(const std::string &path, const HttpRequest &request);
        bool execute(const std::string &script_path, const HttpRequest &request);

    private:
        int exit_code;
        std::map<std::string, std::string> build_environment(const std::string &script_path,
                                                              const HttpRequest &request);
};
