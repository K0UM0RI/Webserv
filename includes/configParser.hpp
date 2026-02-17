#ifndef CONFIGPARSER_HPP
#define CONFIGPARSER_HPP

#include <string>
#include <vector>
#include <map>
#include "stringTools.hpp"
#include "fileMgmnt.hpp"

#define LISTEN "listen"
#define SERVER_NAME "server_name"
#define MAX_BODY_SIZE  "client_max_body_size"
#define ROOT "root"
#define INDEX "index"
#define ERROR_PAGE "error_page"

#define LOCATION "location"
#define PROXY_PASS "proxy_pass"
#define ALLOWED_METHODS "allowed_methods"

#include "config.hpp"

class server;
struct listen;
class location;
struct proxy_pass;


class configParser{

    static void cleanContent(std::string &content , std::vector<std::string> &tokens);
    static void parseListen(struct _listen &lis, std::string &token);
    static void parseError(std::map<int, std::string> &error, std::vector<std::string> &tokens, std::size_t &i);
    static void parse_max_body_size(size_t& max_body_size, std::string &size_str);
    static void parse_location(std::vector<location>& locations, const std::vector<std::string>& tokens, std::size_t& i);
    static void parse_proxy_pass(proxy_pass &pp, const std::vector<std::string>& tokens, std::size_t& i);
    static void fillData(std::vector<server> &servers, std::vector<std::string> &tokens);
    static void valid_data(std::vector<server> &servers);

    public:
        static int parse_config(std::vector<server> &servers, std::string &config_path);
};


#endif