
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    cout << "Waiting for Hamming code..." << endl;

    char buffer[100]; //created to temp store the incoming data
    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);

    int n = recvfrom(serverSocket, buffer, sizeof(buffer),
                     0, (sockaddr*)&clientAddr, &clientLen);

    if (n != 12) {
        cout << "Invalid Hamming code received." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string code(buffer, n);

    cout << "\nReceived Hamming Code: " << code << endl;

    int bits[13] = {0};

    for (int i = 1; i <= 12; i++) {
        if (code[i - 1] != '0' && code[i - 1] != '1') {
            cout << "Invalid data." << endl;
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }
        bits[i] = code[i - 1] - '0';
    }

    int syndrome = 0;

    int parityPositions[] = {1, 2, 4, 8};

    for (int p : parityPositions) {
        int parity = 0;

        for (int i = 1; i <= 12; i++) {
            if ((i & p) != 0) {
                parity ^= bits[i];
            }
        }

        if (parity != 0) {
            syndrome += p;
        }
    }

    if (syndrome == 0) {
        cout << "No error detected." << endl;
    }
    else if (syndrome <= 12) {
        cout << "Error detected at bit position: "
             << syndrome << endl;

        bits[syndrome] ^= 1;

        cout << "Error corrected." << endl;
    }
    else {
        cout << "Invalid syndrome." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int dataPositions[] = {3, 5, 6, 7, 9, 10, 11, 12};

    unsigned char value = 0;

    for (int i = 0; i < 8; i++) {
        value = (value << 1) | bits[dataPositions[i]];
    }

    cout << "Corrected Hamming Code: ";

    for (int i = 1; i <= 12; i++)
        cout << bits[i];

    cout << "\nRecovered ASCII Character: "
         << static_cast<char>(value) << endl;

    cout << "ASCII Value: " << (int)value << endl;

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
