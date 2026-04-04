#include "../includes/config.hpp"



server::server(const unsigned int &id): id(id), max_body_size(1024 * 1024)  {
    listen.host = "0.0.0.0";
    listen.port = -1;

}

servers::servers(std::string config_path){
    configParser::parse_config(ser, config_path);
}

void servers::printConfig() const // for debugging
{
    for (size_t i = 0; i < ser.size(); ++i)
    {
        const server &srv = ser[i];

        std::cout << "==============================" << std::endl;
        std::cout << "Server ID: " << srv.id << std::endl;

        std::cout << "Listen:" << std::endl;
        std::cout << "  Host: " << srv.listen.host << std::endl;
        std::cout << "  Port: " << srv.listen.port << std::endl;

        std::cout << "Server Names:" << std::endl;
        for (size_t j = 0; j < srv.name.size(); ++j)
            std::cout << "  - " << srv.name[j] << std::endl;

        std::cout << "Root: " << srv.root << std::endl;

        std::cout << "Index files:" << std::endl;
        for (size_t j = 0; j < srv.index.size(); ++j)
            std::cout << "  - " << srv.index[j] << std::endl;

        std::cout << "Error pages:" << std::endl;
        for (std::map<int, std::string>::const_iterator it = srv.error.begin();
             it != srv.error.end(); ++it)
        {
            std::cout << "  " << it->first << " -> " << it->second << std::endl;
        }

        std::cout << "Locations:" << std::endl;
        for (size_t j = 0; j < srv.locations.size(); ++j)
        {
            const location &loc = srv.locations[j];
            std::cout << "  ----------------------------" << std::endl;
            std::cout << "  Path:  " << loc.path << std::endl;
            std::cout << "  Root:  " << loc.root << std::endl;
            std::cout << "  Max Body Size: " << srv.max_body_size << std::endl;
            std::cout << "  Index:" << std::endl;
            for (size_t k = 0; k < loc.index.size(); ++k)
                std::cout << "    - " << loc.index[k] << std::endl;
            std::cout << "  Allowed Methods:" << std::endl;
            for (size_t k = 0; k < loc.allowed_methods.size(); ++k)
                std::cout << "    - " << loc.allowed_methods[k] << std::endl;
            std::cout << "  Autoindex: " << (loc.autoindex ? "on" : "off") << std::endl;
            if (loc.redirect_code != 0)
                std::cout << "  Redirect: " << loc.redirect_code << " -> " << loc.redirect_target << std::endl;
            std::cout << "  Upload Enabled: " << (loc.upload_enable ? "on" : "off") << std::endl;
            if (!loc.upload_store.empty())
                std::cout << "  Upload Store: " << loc.upload_store << std::endl;
            if (!loc.cgi_ext.empty() || !loc.cgi_path.empty())
                std::cout << "  CGI: " << loc.cgi_ext << " => " << loc.cgi_path << std::endl;

        }
    }

    std::cout << "==============================" << std::endl;
}


