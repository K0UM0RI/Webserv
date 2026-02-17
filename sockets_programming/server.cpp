# include <iostream>
# include <string>
# include <sys/socket.h>
# include <netinet/in.h>
# include <unistd.h>

using namespace std;

int main ()
{
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server_add;
    server_add.sin_family = AF_INET;
    server_add.sin_port = htons(8080);
    server_add.sin_addr.s_addr = INADDR_ANY;

    bind(server_socket, (const sockaddr *)&server_add, sizeof(server_add));
    listen(server_socket, 5);
    int client_socket = accept(server_socket, nullptr, nullptr);

    char buff[10] = {0};
    while (recv(client_socket, buff,sizeof(buff), 0) > 0) {
        cout << "messag from client: " << buff << endl;
    }
    cout << "safi salina" << endl;
    close(server_socket);
 
}
