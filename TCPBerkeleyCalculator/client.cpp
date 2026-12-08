
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);

    // Use localhost for same-computer testing
    inet_pton(AF_INET, "127.0.0.1",
              &serverAddr.sin_addr);

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Calculator Server!\n";

    int choice;

    while (true) {
        cout << "\n===== TCP CALCULATOR =====\n";
        cout << "1. Arithmetic Calculator\n";
        cout << "2. Trigonometric Calculator\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 3)
            break;

        string request;

        if (choice == 1) {
            double a, b;
            char op;

            cout << "\nEnter first number: ";
            cin >> a;

            cout << "Enter operator (+, -, *, /): ";
            cin >> op;

            cout << "Enter second number: ";
            cin >> b;

            request = "A " + string(1, op) + " " +
                      to_string(a) + " " +
                      to_string(b);

        }
        else if (choice == 2) {
            double angle;
            char op;

            cout << "\n1. sin\n";
            cout << "2. cos\n";
            cout << "3. tan\n";
            cout << "Select operation: ";

            int trigChoice;
            cin >> trigChoice;

            if (trigChoice == 1) op = 's';
            else if (trigChoice == 2) op = 'c';
            else if (trigChoice == 3) op = 't';
            else {
                cout << "Invalid choice\n";
                continue;
            }

            cout << "Enter angle in degrees: ";
            cin >> angle;

            request = "T " + string(1, op) + " " +
                      to_string(angle);

        }
        else {
            cout << "Invalid choice\n";
            continue;
        }

        // Send request to server
        request += "\n";

        send(clientSocket, request.c_str(),
             (int)request.length(), 0);

        // Receive response
        char buffer[1024] = {0};

        int bytes = recv(clientSocket, buffer,
                         sizeof(buffer) - 1, 0);

        if (bytes <= 0) {
            cout << "Server disconnected\n";
            break;
        }

        buffer[bytes] = '\0';

        cout << "\nServer Response: " << buffer << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client disconnected\n";

    return 0;
}
