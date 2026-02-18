// C++ program to illustrate the client application in the
// socket programming
#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fstream>
#include <sstream>
// solaimaneroutby@gmail.com
// password: "17norway37"

void readWholeFile(std::string &content, std::string config_path){
    std::ifstream file(config_path.c_str());
    if (!file.is_open())
        throw std::runtime_error("error opening file");

    std::stringstream buffer;

    buffer << file.rdbuf();
    content = buffer.str();

    file.close();
}

int main(int argc, char* argv[])
{
    
    // creating socket
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    // specifying address
    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = inet_addr("10.14.2.10");

    // sending connection request
    connect(clientSocket, (struct sockaddr*)&serverAddress,
            sizeof(serverAddress));

    // sending data
    std::string input;
    readWholeFile(input, "/home/sbat/pi/pi.txt");
    if (input == "exit" || input.empty()) {
        return 0;
    }
    std::cout << input;
    send(clientSocket, input.c_str(), input.length(), 0);

    // closing socket
    close(clientSocket);

    return 0;
}