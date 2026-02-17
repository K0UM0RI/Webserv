// C++ program to illustrate the client application in the
// socket programming
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
// solaimaneroutby@gmail.com
// password: "17norway37"
int main(int argc, char* argv[])
{
    
    // creating socket
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    // specifying address
    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // sending connection request
    connect(clientSocket, (struct sockaddr*)&serverAddress,
            sizeof(serverAddress));

    // sending data
    while (true) {
        std::string input;
        std::cout << "Enter message to send to server (or 'exit' to quit): ";
        std::getline(std::cin, input);

        if (input == "exit" || input.empty()) {
            break;
        }

        send(clientSocket, input.c_str(), input.length(), 0);
    }

    // closing socket
    close(clientSocket);

    return 0;
}