#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#define GET 1
#define POST 2
#define PUT 3
#define DELETE 4
#define PATCH 5
#define HEAD 6
#define OPTIONS 7
#define CONNECT 8
#define TRACE 9

#define HTTP1 1 // http/1.1
#define HTTP2 2 // http/1.2

#include <string>

class httpRequest{
    public:
    //request line
        int method;
        int httpVersion;
        std::string path;
    //header (format: "key: value") section has to end with a blank line
        std::string host; // mandatory in http/1.1
        std::string userAgent;
        std::string contentType;
        int contentLength;
    //body (format: {"lala": "lala"}) used for some methods
};

#endif 