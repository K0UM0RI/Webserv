# pragma once

# include <string>
# include "request.hpp"
#include "config.hpp"
#include "cgi.hpp"

# define GET "GET"
# define POST "POST"
# define DELETE "DELETE"

class HttpResponseBuilder {

    public:
        HttpResponseBuilder(const HttpRequest &request, const server &server);
        std::string response;

    private:
        std::string www_root;
        std::string errors_root;
        std::string www_index;
        const HttpRequest &req;
        const server &ser;
        CgiHandler cgi_handler;
        
        void build_for_request();
        void build_response(int status, std::string reason, std::string body, std::string type);
        std::string reason_phrase(int status_code) const;
        std::string detect_content_type(const std::string &path) const;
        bool read_file_content(const std::string &path, std::string &content) const;
        std::string get_target(std::string target, const server &ser) const;
        std::string status_to_string(int status_code) const;
        std::string load_error_page_or_fallback(int status_code, const std::string &fallback_text) const;
        void build_error_response(int status_code, const std::string &fallback_text);
        void handle_cgi_request(const std::string &path, const HttpRequest &request);
        void build_bad_request(const std::string &message);
        
};
