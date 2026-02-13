#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include "configParser.hpp"

class servers{
    protected:
        class server{

            struct listen{
                std::string host;
                unsigned int port;
            };

            class location {
                public:
                    std::string path;
                    std::string root;
                    std::string index;
                    location(const std::string &path
                            , const std::string &root
                            , const std::string &index);
            };

            public:
                unsigned int id;
                struct listen listen;
                std::vector<std::string> name;
                std::string root;
                std::vector<std::string> index;
                std::map<int, std::string> error;
                std::vector<location> locations;

                server(const unsigned int &id);
        };

        std::vector<server> ser;
    public:
        servers(std::string config_path);
};


#endif
