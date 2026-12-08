
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa; //stores winsock information 
    WSAStartup(MAKEWORD(2, 2), &wsa); //initializes the winsock library and request winsock version 2.2

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0); //creates udp socket

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);

    string receiverIP;
    cout << "Enter receiver IP address: ";
    cin >> receiverIP;

    if (inet_pton(AF_INET, receiverIP.c_str(),
                  &serverAddr.sin_addr) != 1) {
        cout << "Invalid IP address." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char ch;
    cout << "Enter a character: ";
    cin >> ch;

    int bits[13] = {0};

    int dataPositions[] = {3, 5, 6, 7, 9, 10, 11, 12};
    int parityPositions[] = {1, 2, 4, 8};

    unsigned char value = static_cast<unsigned char>(ch); //converts the character into its ASCII value, which is an integer between 0 and 255

    // Convert ASCII into 8-bit binary
    for (int i = 0; i < 8; i++) {
        bits[dataPositions[i]] =
            (value >> (7 - i)) & 1; //extracting data bits
    }

    // Generate even parity bits
    for (int p : parityPositions) {
        int parity = 0;

        for (int i = 1; i <= 12; i++) {
            if ((i & p) != 0 && i != p) {
                parity ^= bits[i];
            }
        }

        bits[p] = parity;
    }

    string code = ""; // convert array into string as we need string for transmission

    for (int i = 1; i <= 12; i++) {
        code += char('0' + bits[i]);
    }

    cout << "\nGenerated Hamming Code: "
         << code << endl;

    int errorPosition;

    cout << "Enter error position (0 for no error, 1-12 to introduce error): ";
    cin >> errorPosition;

    if (errorPosition >= 1 && errorPosition <= 12) {
        bits[errorPosition] ^= 1;

        code = ""; //code rebuilt into string after adding error

        for (int i = 1; i <= 12; i++) {
            code += char('0' + bits[i]);
        }

        cout << "Code after introducing error: "
             << code << endl;
    }
    else if (errorPosition != 0) {
        cout << "Invalid error position." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    sendto(clientSocket, code.c_str(), (int)code.length(), //code.length() give the number of bytes 
           0, (sockaddr*)&serverAddr, sizeof(serverAddr)); // c_str() provides the data as a character array, serverAddr contain receiver IP and port address

    cout << "\nHamming code sent successfully!" << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
