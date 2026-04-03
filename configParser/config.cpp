#include "../includes/config.hpp"



server::server(const unsigned int &id): id(id), listen_fd(-1), max_body_size(1024 * 1024)  {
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
            std::cout << "  Proxy Pass: " << loc.proxy.url << ":" << loc.proxy.port << std::endl;

        }
    }

    std::cout << "==============================" << std::endl;
}

const server &servers::get_server_by_fd(int fd) const{
    for (size_t i = 0; i < ser.size(); i++) {
        if (ser[i].listen_fd == fd)
            return ser[i];
    }
    throw std::runtime_error("no server found for fd");
}

server &servers::operator[](std::size_t &index){
    return ser[index];
}


