
#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr, clientAddr;
    int clientSize = sizeof(clientAddr);

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for client
    listen(serverSocket, 5);

    cout << "Calculator Server Started...\n";
    cout << "Waiting for client...\n";

    // Accept connection
    clientSocket = accept(serverSocket,
                          (sockaddr*)&clientAddr,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    char buffer[1024];

    while (true) {
        // Receive request
        int bytes = recv(clientSocket, buffer,
                         sizeof(buffer) - 1, 0);

        if (bytes <= 0)
            break;

        buffer[bytes] = '\0';

        string request(buffer);
        stringstream ss(request);

        char type, op;
        double a, b, result = 0;
        bool valid = true;

        ss >> type >> op >> a;

        if (!ss) {
            valid = false;
        } else if (type == 'A') {
            ss >> b;

            if (!ss) {
                valid = false;
            } else {
                switch (op) {
                    case '+': result = a + b; break;
                    case '-': result = a - b; break;
                    case '*': result = a * b; break;
                    case '/':
                        if (b == 0) valid = false;
                        else result = a / b;
                        break;
                    default: valid = false;
                }
            }
        }
        else if (type == 'T') {
            const double PI = acos(-1.0);
            double radians = a * PI / 180.0;

            switch (op) {
                case 's': result = sin(radians); break;
                case 'c': result = cos(radians); break;
                case 't':
                    if (fabs(cos(radians)) < 1e-10)
                        valid = false;
                    else result = tan(radians);
                    break;
                default: valid = false;
            }
        }
        else {
            valid = false;
        }

        string response;

        if (valid) {
            response = "Result = " + to_string(result);
        } else {
            response = "ERROR: Invalid operation or input";
        }

        // Send result to client
        send(clientSocket, response.c_str(),
             (int)response.length(), 0);

        cout << "Request: " << request
             << " | Response: " << response << endl;
    }

    cout << "Client disconnected\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
