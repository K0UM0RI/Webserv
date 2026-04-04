#include "../includes/stringTools.hpp"

bool stringTools::isDelimiter(char c){
    return (c == '{' || c == '}' || c == ';');
}

bool stringTools::isDigits(std::string &str){
    for (std::size_t i = 0; i < str.size(); i++){
        if (!std::isdigit(str[i]))
            return 0;
    }
    return 1;
}

bool stringTools::inRange(std::string &str, double s, double e){
    double d = std::strtod(str.c_str(),NULL);

    return (d >= s && d <= e);
}

bool stringTools::isValidIp(std::string &ip){
    std::vector<std::string> divided;
    bool flag = true;
    std::size_t j = 0;
    while (j < ip.size())
    {
        if (ip[j] == '.' && !flag)
            return 0;
        else if (ip[j] == '.')
            flag = false;
        else
            flag = true;
        j++;
    }

    split(divided, ip, '.');

    if (divided.size() != 4)
        return 0;
    int i = 0;
    while (i < 4){
        if (!isDigits(divided[i]) || !inRange(divided[i], 0, 255))
            return 0;
        i++;
    }
    return 1;
}

void stringTools::split(std::vector<std::string> &tokens, std::string &content){

    std::stringstream ss(content);
    std::string token;

    while (ss >> token) {
        tokens.push_back(token);
    }
}

void stringTools::split(std::vector<std::string> &tokens, const std::string &content, char delimiter) {
    std::stringstream ss(content);
    std::string token;

    while (std::getline(ss, token, delimiter)) {
        // Optional: strict check to avoid empty strings (e.g., if you have "a::b")
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
}
