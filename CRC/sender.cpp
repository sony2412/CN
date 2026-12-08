
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const string GENERATOR = "1101";

// Perform modulo-2 division and return CRC remainder
string calculateCRC(string data) {
    int degree = (int)GENERATOR.length() - 1; // gives number of zeroes to be added, r = m -1

    string dividend = data + string(degree, '0'); //add 0s in the end of data to make dividend

    for (int i = 0; i < (int)data.length(); i++) {
        if (dividend[i] == '1') {
            for (int j = 0; j < (int)GENERATOR.length(); j++) { //if bit = 1, perform XOR
                dividend[i + j] =
                    (dividend[i + j] == GENERATOR[j]) ? '0' : '1'; //if bits are equal store 0, if not store 1
            }
        }
    }

    return dividend.substr(dividend.length() - degree);//extract last degree number of  bits as those are the CRC codewords 
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed." << endl;
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(5000);

    string ip;
    cout << "Enter receiver IP address: ";
    cin >> ip;

    if (inet_pton(AF_INET, ip.c_str(), &receiver.sin_addr) != 1) {
        cout << "Invalid IP address." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string dataword;

    cout << "Enter binary dataword: ";
    cin >> dataword;

    // Validate binary dataword
    if (dataword.empty()) {
        cout << "Dataword cannot be empty." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    for (char bit : dataword) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid dataword. Enter only 0s and 1s." << endl;
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }
    }

    // Generate CRC
    string crc = calculateCRC(dataword);

    // Append CRC to original dataword
    string originalCodeword = dataword + crc;

    cout << "\nGenerator Polynomial: " << GENERATOR << endl;
    cout << "Original Dataword: " << dataword << endl;
    cout << "CRC Remainder: " << crc << endl;
    cout << "Original Codeword: " << originalCodeword << endl;

    // Introduce optional transmission error
    int errorPosition;

    cout << "\nEnter bit position to introduce error (0 for no error): ";
    cin >> errorPosition;

    if (errorPosition < 0 ||
        errorPosition > (int)originalCodeword.length()) {
        cout << "Invalid error position." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string transmittedCodeword = originalCodeword;

    if (errorPosition != 0) {
        int index = errorPosition - 1;

        transmittedCodeword[index] =
            (transmittedCodeword[index] == '0') ? '1' : '0';
    }

    cout << "\nTransmitted Codeword: "
         << transmittedCodeword << endl;

    // Send codeword to receiver
    sendto(clientSocket, transmittedCodeword.c_str(),
           (int)transmittedCodeword.length(), 0,
           (sockaddr*)&receiver, sizeof(receiver));

    cout << "\nWaiting for receiver response..." << endl;

    char response[20] = {};
    sockaddr_in serverResponse{};
    int responseLen = sizeof(serverResponse);

    int n = recvfrom(clientSocket, response,
                     sizeof(response) - 1, 0,
                     (sockaddr*)&serverResponse, &responseLen);

    if (n == SOCKET_ERROR) {
        cout << "Error receiving response." << endl;
    }
    else {
        response[n] = '\0';
        cout << "Receiver Response: " << response << endl;

        if (string(response) == "NACK") {
            cout << "\nError detected! Retransmitting original codeword..."
                 << endl;

            sendto(clientSocket, originalCodeword.c_str(),
                   (int)originalCodeword.length(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            responseLen = sizeof(serverResponse);

            n = recvfrom(clientSocket, response,
                         sizeof(response) - 1, 0,
                         (sockaddr*)&serverResponse, &responseLen);

            if (n != SOCKET_ERROR) {
                response[n] = '\0';
                cout << "Receiver Response: " << response << endl;
            }
            else {
                cout << "Error receiving retransmission response." << endl;
            }
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
