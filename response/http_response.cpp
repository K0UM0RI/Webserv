# include "../includes/http_response.hpp"
# include <sstream>
# include <fstream>


HttpResponseBuilder::HttpResponseBuilder(HttpRequest request, const server &ser)
{
    www_root = ser.root;
     www_index =  ser.index[0];

    for(size_t i = 0; i < ser.locations.size(); ++i)
    {
        if (request.target == ser.locations[i].path) // simple prefix match
        {
            www_root = ser.locations[i].root;
            www_index =  ser.locations[i].index[0];
            break;
        }
    }
    std::cout << "www_root : " << www_root << std::endl;

};



std::string HttpResponseBuilder::build_response(const resp &resp_infos) const{
    std::ostringstream response;

    response << "HTTP/1.1 " << resp_infos.status_code << " " << resp_infos.reason << "\r\n";
    response << "Content-Type: " << resp_infos.content_type << "\r\n";
    response << "Content-Length: " << resp_infos.body.size() << "\r\n";
    response << "Connection: close\r\n\r\n";
    response << resp_infos.body;
    return response.str();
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

std::string HttpResponseBuilder::build_error_response(int status_code, const std::string &fallback_text, resp &resp_infos) const{
 resp_infos.status_code = status_code;
 resp_infos.reason = reason_phrase(status_code);
 resp_infos.body = load_error_page_or_fallback(status_code, fallback_text);
 resp_infos.content_type = (resp_infos.body == fallback_text) ? "text/plain" : "text/html";
 return build_response(resp_infos);
}


std::string HttpResponseBuilder::handle_cgi_request(const std::string &path, const HttpRequest &request, resp &resp_infos) const
{
    std::string cgi_output;
    int exit_code = 0;

    if (!cgi_handler.execute(path, request, cgi_output, exit_code))
        return build_error_response(500, "CGI execution failed\n", resp_infos);

    resp_infos.status_code = 200;
    resp_infos.reason = reason_phrase(200);
    resp_infos.body = cgi_output;
    resp_infos.content_type = "text/html";
    return build_response(resp_infos);
}

std::string HttpResponseBuilder::build_for_request(const HttpRequest &request, const server &ser) const
{
    resp resp_infos;
    std::string target = get_target(request.target, ser);

    if (target.find("..") != std::string::npos)
        return build_error_response(403, "Forbiden path\n", resp_infos);

    std::string path = www_root + target;
    std::cout << "path : " << path << std::endl;

    if (cgi_handler.is_cgi_request(path))
        return handle_cgi_request(path, request, resp_infos);

    if (request.method == GET)
    {
        std::string file_content;
        if (!read_file_content(path, file_content))
            return build_error_response(404, "File not found: " + target + "\n", resp_infos);
        resp_infos.status_code = 200;
        resp_infos.reason = reason_phrase(200);
        resp_infos.body = file_content;
        resp_infos.content_type = detect_content_type(path);
        return build_response(resp_infos);
    }
    if (request.method == POST)
    {
        resp_infos.status_code = 200;
        resp_infos.reason = reason_phrase(200);
        resp_infos.body = "Received POST request for: " + request.target + "\nBody:\n" + request.body;
        resp_infos.content_type = "text/plain";
        return build_response(resp_infos);
    }

    if (request.method == DELETE)
    {
        resp_infos.status_code = 200;
        resp_infos.reason = reason_phrase(200);
        resp_infos.body = "Received DELETE request for: " + request.target;
        resp_infos.content_type = "text/plain";
        return build_response(resp_infos);
    }
    return build_error_response(405, "Method Not Allowed\n", resp_infos);
}

std::string HttpResponseBuilder::build_bad_request(const std::string &message) const{
    resp resp_infos;
    return build_error_response(400, message + "\n", resp_infos);
}