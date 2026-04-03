#include "../includes/configParser.hpp"

void configParser::cleanContent(std::string &content, std::vector<std::string> &tokens){
    std::string helper;
    for (std::size_t i = 0; i < content.size(); i++){
        if (stringTools::isDelimiter(content[i]))
        {
            helper += ' ';
            helper += content[i];
            helper += ' ';  //(eg : server{ name kaka ;  }) 
        }
        else if (content[i] == '#'){
            do
                i++;
            while(i < content.size() && content[i] != '\n');
        }
        else
            helper += content[i];
    }
    content = helper;
    stringTools::split(tokens, content);
}

void configParser::parseListen(struct _listen &lis, std::string &token){
    std::vector<std::string> divided;

    stringTools::split(divided, token, ':');

    if (divided.size() == 2){
        if (!stringTools::isValidIp(divided[0]))
            throw std::runtime_error("bad ip adress");
        if (!stringTools::isDigits(divided[1]) || !stringTools::inRange(divided[1], 0, 65535))
            throw std::runtime_error("bad port number");
        lis.host = divided[0];
        lis.port = std::atoi(divided[1].c_str());
    }else if (divided.size() == 1) {
        if (stringTools::isValidIp(divided[0]))
            throw std::runtime_error("bad listen data");
        else if (stringTools::isDigits(divided[0]) && stringTools::inRange(divided[0], 0, 65535)){
            lis.host = "0.0.0.0";
            lis.port = std::atoi(divided[0].c_str());
        }
        else
            throw std::runtime_error("bad listen data");
    } else
        throw std::runtime_error("bad listen data");
}

void configParser::parseError(std::map<int, std::string> &error, std::vector<std::string> &tokens, std::size_t &i){
    std::vector<std::string> parts;

    while (i < tokens.size() && tokens[i] != ";")
    {
        parts.push_back(tokens[i]);
        i++;
    }

    if (parts.size() < 2)
        throw std::runtime_error("bad error data");
    
    std::size_t l = 0;
    while (l < parts.size() - 1){
        int code = std::atoi(parts[l].c_str());
        if (code < 300 || code > 599) {
            throw std::runtime_error("bad error data");
        }
        error[code] = parts[parts.size() - 1];
        l++;
    }
}

void configParser::parse_max_body_size(size_t& max_body_size, std::string &size_str) {
    if (size_str.empty())
        throw std::runtime_error("bad config file: client_max_body_size value is empty");

    char last_char = size_str[size_str.size() - 1];
    std::string number_part = size_str;

    if (last_char == 'K' || last_char == 'k') {
        number_part = size_str.substr(0, size_str.size() - 1);
        max_body_size = std::atoi(number_part.c_str()) * 1024; // Convert KB to bytes
    }
    else if (last_char == 'M' || last_char == 'm') {
        number_part = size_str.substr(0, size_str.size() - 1);
        max_body_size = std::atoi(number_part.c_str()) * 1024 * 1024; // Convert MB to bytes
    }
    else if (last_char == 'G' || last_char == 'g') {
        number_part = size_str.substr(0, size_str.size() - 1);
        max_body_size = std::atoi(number_part.c_str()) * 1024 * 1024 * 1024; // Convert GB to bytes
    }
    else {
        if (!stringTools::isDigits(size_str))
            throw std::runtime_error("bad config file: client_max_body_size value is not a valid integer");
        max_body_size = std::atoi(size_str.c_str()); // Assume it's in bytes if no suffix
    }
}

void configParser::parse_proxy_pass(proxy_pass& pp, const std::vector<std::string>& tokens, std::size_t& i) {
    if (i >= tokens.size())
        throw std::runtime_error("bad config file: expected value after 'proxy_pass'");

    std::string token = tokens[i];
    
    // Extract port from the end if present (format: url:port or protocol://host:port)
    std::size_t last_colon = token.rfind(':');
    std::string port_str;
    
    // Check if the last colon is part of a port number (not part of the protocol)
    if (last_colon != std::string::npos && last_colon > 0) {
        std::string potential_port = token.substr(last_colon + 1);
        
        // Verify it's actually a port (all digits)
        if (stringTools::isDigits(potential_port) && stringTools::inRange(potential_port, 0, 65535)) {
            port_str = potential_port;
            token = token.substr(0, last_colon);  // Remove the port from token
        }
    }
    
    // Set URL
    pp.url = token;
    
    // Set port - use provided port or default based on protocol
    if (!port_str.empty()) {
        pp.port = std::atoi(port_str.c_str());
    } else {
        pp.port = (pp.url.find("https://") == 0) ? 443 : 80;
    }
    
    // Check for protocol prefix and add if missing (defaults to http://)
    if (pp.url.find("http://") != 0 && pp.url.find("https://") != 0) {
        pp.url = "http://" + pp.url;  // Default to http:// if no protocol specified
    }

    i++; // Move past the proxy_pass value

}
void configParser::parse_location(std::vector<location>& locations, const std::vector<std::string>& tokens, std::size_t& i) {
    const std::size_t length = tokens.size();
    if (i >= length)
        throw std::runtime_error("bad config file: expected location path");

    // `i` points to the location path token (e.g. "/images")
    const std::string path = tokens[i];
    if (path.empty())
        throw std::runtime_error("bad config file: expected location path");

    // Expect '{'
    if (++i >= length || tokens[i] != "{")
        throw std::runtime_error("bad config file: expected '{' after location path");
    ++i; // skip '{'

    location newLocation;
    newLocation.path = path;

    while (i < length && tokens[i] != "}") {
        if (tokens[i] == ROOT) {
            if (++i >= length)
                throw std::runtime_error("bad config file: expected value after 'root'");
            newLocation.root = tokens[i];
            if (++i >= length || tokens[i] != ";")
                throw std::runtime_error("bad config file: expected ';' after root");
            ++i; // skip ';'
        }
        else if (tokens[i] == INDEX) {
            if (++i >= length)
                throw std::runtime_error("bad config file: expected value after 'index'");

            // Keep the first index value; ignore extras until ';'
            while (i < length && tokens[i] != ";") {
                newLocation.index.push_back(tokens[i]);
                ++i;
            }

            if (i >= length || tokens[i] != ";")
                throw std::runtime_error("bad config file: expected ';' after index");
            ++i; // skip ';'
        }
        else if (tokens[i] == PROXY_PASS) {
            if (++i >= length)
                throw std::runtime_error("bad config file: expected value after 'proxy_pass'");
            parse_proxy_pass(newLocation.proxy, tokens, i);
            if (i >= length || tokens[i] != ";")
                throw std::runtime_error("bad config file: expected ';' after proxy_pass");
            ++i; // skip ';'

        }   
        else if (tokens[i] == ALLOWED_METHODS) {
            if (++i >= length)
                throw std::runtime_error("bad config file: expected value after 'allowed_methods'");

            while (i < length && tokens[i] != ";") {
                newLocation.allowed_methods.push_back(tokens[i]);
                ++i;
            }

            if (i >= length || tokens[i] != ";")
                throw std::runtime_error("bad config file: expected ';' after allowed_methods");
            ++i; // skip ';'
        }
        else {
            throw std::runtime_error("bad config file: unexpected token in location block");
        }
    }


    if (i >= length || tokens[i] != "}")
        throw std::runtime_error("bad config file: expected '}' to close location block");
    ++i; // skip '}'

    locations.push_back(newLocation);
}

void configParser::fillData(std::vector<server> &servers, std::vector<std::string> &tokens){
    std::size_t length = tokens.size();
    int j = -1;

    for (std::size_t i = 0; i < length; i++) {
        if (tokens[i] == "server") {
            i++; // Move past 'server'
            if (tokens[i] != "{")
                throw std::runtime_error("bad config file: expected '{' after server");

            i++; // Skip '{'
            servers.push_back(server(++j));

            // Parse server config inside the block
            while (i < length && tokens[i] != "}") { 
                if (tokens[i] == LISTEN && ++i < length - 1)
                    parseListen(servers[j].listen, tokens[i++]);
                else if (tokens[i] == SERVER_NAME) {
                    while (++i < length && tokens[i] != ";") {
                        servers[j].name.push_back(tokens[i]);
                    }
                }
                else if (tokens[i] == ROOT) {
                    servers[j].root = tokens[++i];
                    i++;
                }
                else if (tokens[i] == INDEX) {
                    while (++i < length && tokens[i] != ";") {
                        servers[j].index.push_back(tokens[i]);
                    }
                }
                else if (tokens[i] == MAX_BODY_SIZE) {
                    std::string size_str = tokens[++i];
                    parse_max_body_size(servers[j].max_body_size, size_str); // Validate max body size format
                    i++;
                }
                else if (tokens[i] == ERROR_PAGE && ++i < length - 1)
                    parseError(servers[j].error, tokens, i);
                else if (tokens[i] == LOCATION) {
                    if (++i >= length)
                        throw std::runtime_error("bad config file: expected location path");
                    parse_location(servers[j].locations, tokens, i);

                    if (servers[j].locations.back().root.empty())
                            servers[j].locations.back().root = servers[j].root; // Inherit server root if location root is empty
                    continue; // location blocks do not end with ';'
                }
                else 
                    throw std::runtime_error("bad config file: unexpected token in server block");

                // Expect semicolon after each configuration item
                if (tokens[i] != ";")
                    throw std::runtime_error("bad config file: expected ';' after config entry");
                i++; // skip ';'
            }

            if (tokens[i] != "}")
                throw std::runtime_error("bad config file: expected '}' to close server block");
        }
    }
}

void configParser::valid_data(std::vector<server> &servers){
    for (size_t i = 0; i < servers.size(); ++i)
    {
        std::ostringstream oss;
        oss << servers[i].id;
        std::string id = oss.str();

        if (servers[i].name.empty())
            throw std::runtime_error("bad config file: missing server_name in server block : " + id);
        if (servers[i].listen.port == -1)
            throw std::runtime_error("bad config file: missing listen port in server block : " + id);
        if (servers[i].root.empty())
            throw std::runtime_error("bad config file: missing root in server block : " + id);
        if (servers[i].index.empty())
            throw std::runtime_error("bad config file: missing index in server block : " + id);
        if (servers[i].max_body_size <= 0)
            throw std::runtime_error("bad config file: client_max_body_size cannot be zero in server block : " + id);
    }
}


int configParser::parse_config(std::vector<server> &servers, std::string &config_path){
    
    std::string content;
    std::vector<std::string> tokens;

    readWholeFile(content, config_path);
    cleanContent(content, tokens);

    
    // for (std::size_t i = 0; i < tokens.size(); i++) // for Debugging 
    //     std::cout << tokens[i] << std::endl;

    fillData(servers, tokens);
    valid_data(servers); 
    

    

    (void)servers;
    return 0;
}