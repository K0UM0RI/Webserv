# include "../includes/parse_request.hpp"


HttpRequest::HttpRequest() : is_valid(false) {}

std::string HttpRequest::toDebugString() const {
    std::ostringstream oss;

    oss << "HttpRequest {\n";
    oss << "  is_valid: " << (is_valid ? "true" : "false") << "\n";
    oss << "  method: \"" << method << "\"\n";
    oss << "  target: \"" << target << "\"\n";
    oss << "  version: \"" << version << "\"\n";
    oss << "  headers_count: " << headers.size() << "\n";
    oss << "  headers: {\n";

    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
        oss << "    \"" << it->first << "\": \"" << it->second << "\"\n";

    oss << "  }\n";
    oss << "  body: \"" << body << "\"\n";
    oss << "  error: \"" << error << "\"\n";
    oss << "}";

    return oss.str();
}

std::ostream &operator<<(std::ostream &os, const HttpRequest &request) {
    os << request.toDebugString();
    return os;
}


bool HttpRequestParser::is_supported_method(const std::string &method) const {
    return method == "GET" || method == "POST" || method == "DELETE";
}

std::string HttpRequestParser::trim(const std::string &value) const {
    std::string::size_type start = 0;
    while (start < value.size() && (value[start] == ' ' || value[start] == '\t' || value[start] == '\r' || value[start] == '\n'))
        ++start;
    std::string::size_type end = value.size();
    while (end > start && (value[end - 1] == ' ' || value[end - 1] == '\t' || value[end - 1] == '\r' || value[end - 1] == '\n'))
        --end;
    return value.substr(start, end - start);
}


HttpRequest HttpRequestParser::parse(const std::string  &Http_request) const
{
    HttpRequest request;

    std::string::size_type header_end = Http_request.find("\r\n\r\n");
    if (header_end == std::string::npos)
        throw std::runtime_error("invalid request: missing header-body separator");
       
    std::string header_block = Http_request.substr(0, header_end);
    request.body = Http_request.substr(header_end + 4);
    std::string::size_type line_end = header_block.find("\r\n");
    std::string request_line;
    if (line_end != std::string::npos)
        request_line = header_block.substr(0, line_end);
    else
        throw std::runtime_error("invalid request: missing request line");
    
    std::string::size_type first_space = request_line.find(' ');
    std::string::size_type second_space = request_line.find(' ', first_space + 1);
    if (first_space == std::string::npos || second_space == std::string::npos)
        throw std::runtime_error("invalid request line: missing fields");

    request.method = request_line.substr(0, first_space);
    request.target = request_line.substr(first_space + 1, second_space - first_space - 1);
    std::cout << request.target << std::endl;
    request.version = request_line.substr(second_space + 1);

    if (request.method.empty() || request.target.empty() || request.version.empty())
        throw std::runtime_error("invalid request line: empty fields");
    
    if (request.version != "HTTP/1.1")
        throw std::runtime_error("unsupported HTTP version");

    if (!is_supported_method(request.method))
        throw std::runtime_error("unsupported HTTP method");

    if (line_end != std::string::npos) {
        std::string::size_type current = line_end + 2;
        while (current < header_block.size()) {
            std::string::size_type next = header_block.find("\r\n", current);
            std::string line;
            if (next == std::string::npos) {
                line = header_block.substr(current);
                current = header_block.size();
            } else {
                line = header_block.substr(current, next - current);
                current = next + 2;
            }
            std::string::size_type colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string name = trim(line.substr(0, colon_pos));
                std::string value = trim(line.substr(colon_pos + 1));
                request.headers[name] = value;
            }
        }
    }  
    request.is_valid = true;
    return request;
}