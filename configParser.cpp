#include "configParser.hpp"

void configParser::cleanContent(std::string &content){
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
}

void configParser::parseListen(struct _listen &lis, std::string &token){
    std::vector<std::string> divided;

    stringTools::split(divided, token, ':');

    if (divided.size() == 2){
        if (!stringTools::isValidIp(divided[0]))
            throw std::runtime_error("bad ip adress");
        if (!stringTools::isInt(divided[1]) || !stringTools::inRange(divided[1], 0, 65535))
            throw std::runtime_error("bad port number");
        lis.host = divided[0];
        lis.port = std::atoi(divided[1].c_str());
    }else if (divided.size() == 1) {
        if (stringTools::isValidIp(divided[0])){
            lis.host = divided[0];
            lis.port = 8080;
        }
        else if (stringTools::isInt(divided[0]) && stringTools::inRange(divided[0], 0, 65535)){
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

void configParser::parse_proxy_pass(proxy_pass& pp, const std::vector<std::string>& tokens, std::size_t& i) {
    if (i >= tokens.size())
        throw std::runtime_error("bad config file: expected value after 'proxy_pass'");

    const std::string& token = tokens[i];
    std::vector<std::string> parts;
    stringTools::split(parts, token, ':');
    if (parts.size() < 2)
        throw std::runtime_error("bad config file: expected format 'url:port' for proxy_pass");
    if (parts.size() == 3)
    {
        pp.url = parts[0] + ":" + parts[1]; // Combine URL and port for the proxy_pass URL
    }
    else if (parts.size() == 2)
    {
        pp.url = parts[0]; // URL without port, default to 80
        parts.push_back("80"); // Add default port for validation
    }

    
    // Combine URL and port for the proxy_pass UR // Combine URL and port for the proxy_pass URL

    if (!stringTools::isInt(parts[2]) || !stringTools::inRange(parts[2], 0, 65535))
        throw std::runtime_error("bad config file: invalid port number in proxy_pass");

    pp.port = std::atoi(parts[2].c_str());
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
        if (tokens[i] == "root") {
            if (++i >= length)
                throw std::runtime_error("bad config file: expected value after 'root'");
            newLocation.root = tokens[i];
            if (++i >= length || tokens[i] != ";")
                throw std::runtime_error("bad config file: expected ';' after root");
            ++i; // skip ';'
        }
        else if (tokens[i] == "index") {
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
            parse_proxy_pass(newLocation.proxy_pass, tokens, i);
            if (i >= length || tokens[i] != ";")
                throw std::runtime_error("bad config file: expected ';' after proxy_pass");
            ++i; // skip ';'

        }   
        else if (tokens[i] == "allowed_methods") {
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
                else if (tokens[i] == ERROR_PAGE && ++i < length - 1)
                    parseError(servers[j].error, tokens, i);
                else if (tokens[i] == LOCATION) {
                    if (++i >= length)
                        throw std::runtime_error("bad config file: expected location path");
                    parse_location(servers[j].locations, tokens, i);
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



int configParser::parse_config(std::vector<server> &servers, std::string &config_path){
    std::string content;

    readWholeFile(content, config_path);

    cleanContent(content);


    std::vector<std::string> tokens;
    stringTools::split(tokens, content);

    // for (std::size_t i = 0; i < tokens.size(); i++) // for Debugging 
    //     std::cout << tokens[i] << std::endl;

    fillData(servers, tokens);

    (void)servers;
    return 0;
}