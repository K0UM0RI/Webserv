#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include "configParser.hpp"

struct _listen{
                std::string host;
                long port;
            };


#include <string>
#include <vector>



typedef struct proxy_pass
    {
        std::string url;
        int port; // URL for proxy pass
    } proxy_pass;

class location {
public:
    std::string path;               // Path for the location, e.g., "/images"
    std::string root;               // Root directory for the location  // if root is empty, it will inherit the server root
    std::vector<std::string> index;
    std::vector<std::string> allowed_methods; 
    proxy_pass proxy_pass;
     // URL for proxy pass
    location() : path(""), root("") {proxy_pass.url = ""; proxy_pass.port = -1;};
};

class server{


            public:
                unsigned int id;
                struct _listen listen;
                int listen_fd;
                std::vector<std::string> name;
                std::string root;
                std::vector<std::string> index;
                std::map<int, std::string> error;
                size_t max_body_size;
                std::vector<location> locations;

                server(const unsigned int &id);
        };

class servers{
        std::vector<server> ser;
    public:
        servers(std::string config_path);

        std::vector<server> &data(){ return ser; }
        const std::vector<server> &data() const { return ser; }
        
        void printConfig() const;
        server &operator[](std::size_t &index){
            return ser[index];
        }
};


#endif
