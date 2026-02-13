#include "configParser.hpp"

void configParser::cleanContent(std::string &content){
    std::string helper;
    for (std::size_t i = 0; i < content.size(); i++){
        if (stringTools::isDelimiter(content[i]))
        {
            helper += ' ';
            helper += content[i];
            helper += ' ';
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

void configParser::parseListen(server &ser, std::string token){
    std::vector<std::string> divided;

    stringTools::split(divided, token, ':');

    if (divided.size() == 2){
        if (!stringTools::isValidIp(divided[0]))
            throw std::runtime_error("bad ip adress");
        if (!stringTools::isInt(divided[1]) || !stringTools::inRange(divided[1], 0, 65535))
            throw std::runtime_error("bad port number");
        ser.listen.host = divided[0];
        ser.listen.port = std::atoi(divided[1].c_str());
    }else if (divided.size() == 1) {
        if (stringTools::isValidIp(divided[0])){
            ser.listen.host = divided[0];
            ser.listen.port = 8080;
        }
        else if (stringTools::isInt(divided[0]) && stringTools::inRange(divided[0], 0, 65535)){
            ser.listen.host = "0.0.0.0";
            ser.listen.port = std::atoi(divided[0].c_str());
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

void configParser::fillData(std::vector<server> &servers, std::vector<std::string> &tokens){
    std::size_t length = tokens.size();
    int j = -1;
    for (std::size_t i = 0; i < length; i++){
        if (tokens[i] == "server")
        {
            i++;
            if (tokens[i] != "{")
                throw std::runtime_error("bad config file");
            i++;
            servers.push_back(server(++j));
            while (i + 2 < length && tokens[i] != "}"){
                if (tokens[i] == LISTEN)
                    parseListen(servers[j], tokens[++i]);
                else if (tokens[i] == SERVER_NAME){
                    while (++i < length && tokens[i] != ";")
                    {
                        servers[j].name.push_back(tokens[i]);
                    }
                }
                if (tokens[i] == ROOT){
                    servers[j].root = tokens[++i];
                }
                if (tokens[i] == INDEX){
                    while (++i < length && tokens[i] != ";")
                    {
                        servers[j].index.push_back(tokens[i]);
                    }
                }
                if (tokens[i] == ERROR_PAGE)
                    parseError(servers[j].error, tokens, ++i);
                if (tokens[i] == LOCATION){
                    i++;
                    if (tokens[i] != "{")
                        throw std::runtime_error("bad config file");
                    i++;
                    //parse location same way
                    continue; //to not check for ";"
                }
                if (tokens[i] == PROXY_PASS){
                    //parse proxy same way
                }
                if (tokens[i] != ";")
                        throw std::runtime_error("bad config file");
                i++;
            }

            if (tokens[i] != "}")
                throw std::runtime_error("bad config file");
            i++;
        }
    }
}


int configParser::parse_config(std::vector<server> &servers, std::string config_path){
    std::string content;

    readWholeFile(content, config_path);

    cleanContent(content);

    std::vector<std::string> tokens;
    stringTools::split(tokens, content);

    fillData(servers, tokens);

    (void)servers;
    return 0;
}