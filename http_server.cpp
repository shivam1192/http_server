#include <iostream>
#include <sstream> 
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

using namespace std;

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        cerr << "Socket creation failed" << endl;
        return 1;
    }

    sockaddr_in sock_address{};
    sock_address.sin_family = AF_INET;
    sock_address.sin_port = htons(8080);
    sock_address.sin_addr.s_addr = INADDR_ANY;

    if (::bind(sock, (struct sockaddr*)&sock_address, sizeof(sock_address)) < 0) {
        cerr << "Bind failed" << endl;
        close(sock);
        return 1;
    }

    if (listen(sock, 5) < 0) {
        cerr << "Listen failed" << endl;
        close(sock);
        return 1;
    }

    cout << "Waiting for client on port 8080..." << endl;

    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    int client_sock = accept(sock, (struct sockaddr*)&client_addr, &client_len);
    if (client_sock < 0) {
        cerr << "Accept failed" << endl;
        close(sock);
        return 1;
    }

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(client_addr.sin_addr), client_ip, INET_ADDRSTRLEN);
    cout << "Client connected from IP: " << client_ip << ", port: " << ntohs(client_addr.sin_port) << endl;

    // Read full HTTP request
    char buffer[1024];
    string request_data;
    ssize_t bytes_received;

    while ((bytes_received = recv(client_sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        request_data += buffer;
        if (request_data.find("\r\n\r\n") != string::npos) break;
    }

    cout << "Received buffer:\n" << request_data;

    // Parse HTTP request
    istringstream stream(request_data);
    string request_line;
    getline(stream, request_line);
    istringstream line_stream(request_line);

    string method, path, version;
    line_stream >> method >> path >> version;

    cout << "Parsed method: " << method << ", path: " << path << ", version: " << version << endl;

    // Send HTTP response
    string body = "Hello, World!";
    ostringstream response;
    response << version << " 200 OK\r\n"
             << "Content-Type: text/plain\r\n"
             << "Content-Length: " << body.size() << "\r\n"
             << "Connection: close\r\n"
             << "\r\n"
             << body;

    send(client_sock, response.str().c_str(), response.str().length(), 0);
    cout << "Response sent\n";

    close(client_sock);
    close(sock);

    return 0;
}
