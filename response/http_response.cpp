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
    std::cout << "www_root : " << www_root << std::endl;
    build_for_request();
};



void HttpResponseBuilder::build_response(const resp &resp_infos){
    std::ostringstream ress;

    ress << "HTTP/1.1 " << resp_infos.status_code << " " << resp_infos.reason << "\r\n";
    ress << "Content-Type: " << resp_infos.content_type << "\r\n";
    ress << "Content-Length: " << resp_infos.body.size() << "\r\n";
    ress << "Connection: close\r\n\r\n";
    ress << resp_infos.body;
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

void HttpResponseBuilder::build_error_response(int status_code, const std::string &fallback_text, resp &resp_infos){
 resp_infos.status_code = status_code;
 resp_infos.reason = reason_phrase(status_code);
 resp_infos.body = load_error_page_or_fallback(status_code, fallback_text);
 resp_infos.content_type = (resp_infos.body == fallback_text) ? "text/plain" : "text/html";
 build_response(resp_infos);
}


void HttpResponseBuilder::handle_cgi_request(const std::string &path, const HttpRequest &request, resp &resp_infos)
{
    std::string cgi_output;
    int exit_code = 0;

    if (!cgi_handler.execute(path, request, cgi_output, exit_code))
    {
        build_error_response(500, "CGI execution failed\n", resp_infos);
        return ;
    }

    resp_infos.status_code = 200;
    resp_infos.reason = reason_phrase(200);
    resp_infos.body = cgi_output;
    resp_infos.content_type = "text/html";
    return build_response(resp_infos);
}

void HttpResponseBuilder::build_for_request()
{
    resp resp_infos;
    std::string target = get_target(req.target, ser);

    if (target.find("..") != std::string::npos)
        return build_error_response(403, "Forbiden path\n", resp_infos);

    std::string path = www_root + target;
    std::cout << "path : " << path << std::endl;

    if (cgi_handler.is_cgi_request(path))
        return handle_cgi_request(path, req, resp_infos);

    if (req.method == GET)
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
    if (req.method == POST)
    {
        resp_infos.status_code = 200;
        resp_infos.reason = reason_phrase(200);
        resp_infos.body = "Received POST request for: " + req.target + "\nBody:\n" + req.body;
        resp_infos.content_type = "text/plain";
        return build_response(resp_infos);
    }

    if (req.method == DELETE)
    {
        resp_infos.status_code = 200;
        resp_infos.reason = reason_phrase(200);
        resp_infos.body = "Received DELETE request for: " + req.target;
        resp_infos.content_type = "text/plain";
        return build_response(resp_infos);
    }
    return build_error_response(405, "Method Not Allowed\n", resp_infos);
}

void HttpResponseBuilder::build_bad_request(const std::string &message){
    resp resp_infos;
    return build_error_response(400, message + "\n", resp_infos);
}
