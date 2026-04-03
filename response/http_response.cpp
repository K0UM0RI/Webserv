# include "../includes/http_response.hpp"
# include <sstream>
# include <fstream>


HttpResponseBuilder::HttpResponseBuilder(const HttpRequest &request, const server &server) : req(request) , ser(server)
{
    www_root = ser.root;
    www_index =  ser.index[0];

    for(size_t i = 0; i < ser.locations.size(); ++i)
    {
        if (req.target == ser.locations[i].path) // simple prefix match
        {
            www_root = ser.locations[i].root;
            www_index =  ser.locations[i].index[0];
            break;
        }
    }
    errors_root = www_root + "/errors";
    std::cout << "www_root : " << www_root << std::endl;
    build_for_request();
};



void HttpResponseBuilder::build_response(int status, std::string reason, std::string body, std::string type){
    std::ostringstream ress;

    ress << "HTTP/1.1 " << status << " " << reason << "\r\n";
    ress << "Content-Type: " << type << "\r\n";
    ress << "Content-Length: " << body.size() << "\r\n";
    ress << "Connection: close\r\n\r\n";
    ress << body;
    response = ress.str();
}

std::string HttpResponseBuilder::get_target(std::string target, const server &ser) const{

    std::string::size_type query_pos = target.find('?');
    if (query_pos != std::string::npos)
        target = target.substr(0, query_pos);
    for (size_t i = 0; i < ser.locations.size(); ++i)
    {
        if (target == ser.locations[i].path) // simple prefix match
        {
           return ("/" + www_index);
        }
    }
    
    if (target.empty() || target == "/")
        return ("/" + www_index);
    if (target[target.size() - 1] == '/')
        return target + www_index;
    return target;
}

std::string HttpResponseBuilder::detect_content_type(const std::string &path) const{
    std::string::size_type dot_pos = path.rfind('.');
    if (dot_pos == std::string::npos)
        return "application/octet-stream";
    std::string ext = path.substr(dot_pos + 1);
    if (ext == "html" || ext == "htm")
        return "text/html";
    if (ext == "css")
        return "text/css";
    if (ext == "js")
        return "application/javascript";
    if (ext == "jpg" || ext == "jpeg")
        return "image/jpeg";
    if (ext == "png")
        return "image/png";
    if (ext == "gif")
        return "image/gif";
    if (ext == "txt")
        return "text/plain";
    return "application/octet-stream";
}

std::string HttpResponseBuilder::status_to_string(int status_code) const{
    std::ostringstream oss;
    oss << status_code;
    return oss.str();
}

std::string HttpResponseBuilder::reason_phrase(int status_code) const{
    if (status_code == 200)
        return "OK";
    if (status_code == 400)
        return "Bad Request";
    if (status_code == 403)
        return "Forbidden";
    if (status_code == 404)
        return "Not Found";
    if (status_code == 405)
        return "Method Not Allowed";
    if (status_code == 500)
        return "Internal Server Error";
    return "Unknown";
}

bool HttpResponseBuilder::read_file_content(const std::string &path, std::string &content) const{
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    if (!file.is_open())
        return false;

    std::ostringstream buffer;
    buffer << file.rdbuf();
    content = buffer.str();
    return true;
}

std::string HttpResponseBuilder::load_error_page_or_fallback(int status_code, const std::string &fallback_text) const{
    std::string error_path = errors_root + "/" + status_to_string(status_code) + ".html";
    std::string body;

    if (read_file_content(error_path, body))
        return body;
    return fallback_text;
}

void HttpResponseBuilder::build_error_response(int status_code, const std::string &fallback_text){
    std::string body = load_error_page_or_fallback(status_code, fallback_text);
    std::string type = (body == fallback_text) ? "text/plain" : "text/html";
    build_response(status_code, reason_phrase(status_code), body, type);
}


void HttpResponseBuilder::handle_cgi_request(const std::string &path, const HttpRequest &request)
{
    std::string cgi_output;
    int exit_code = 0;

    if (!cgi_handler.execute(path, request, cgi_output, exit_code))
        build_error_response(500, "CGI execution failed\n");
    else
        build_response(200, reason_phrase(200), cgi_output, "text/html");
}

void HttpResponseBuilder::build_for_request()
{
    std::string target = get_target(req.target, ser);

    if (target.find("..") != std::string::npos)
        return build_error_response(403, "Forbiden path\n");

    std::string path = www_root + target;
    std::cout << "path : " << path << std::endl;

    if (cgi_handler.is_cgi_request(path))
        handle_cgi_request(path, req);

    else if (req.method == GET)
    {
        std::string file_content;
        if (!read_file_content(path, file_content))
            return build_error_response(404, "File not found: " + target + "\n");
        return build_response(200, reason_phrase(200), file_content, detect_content_type(path));
    }

    else if (req.method == POST)
        build_response(200, reason_phrase(200),
                                    "Received POST request for: " + req.target + "\nBody:\n" + req.body,
                                    "text/plain");

    else if (req.method == DELETE)
        return build_response(200, reason_phrase(200), "Received DELETE request for: " + req.target, "text/plain");

    return build_error_response(405, "Method Not Allowed\n");
}

void HttpResponseBuilder::build_bad_request(const std::string &message){
    return build_error_response(400, message + "\n");
}
