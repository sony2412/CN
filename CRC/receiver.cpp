
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const string GENERATOR = "1101";

// Perform modulo-2 division and return remainder
string calculateRemainder(string codeword) {

    for (int i = 0;
         i <= (int)codeword.length() - (int)GENERATOR.length();
         i++) {

        if (codeword[i] == '1') {

            for (int j = 0; j < (int)GENERATOR.length(); j++) {

                codeword[i + j] =
                    (codeword[i + j] == GENERATOR[j]) ? '0' : '1';
            }
        }
    }

    int degree = (int)GENERATOR.length() - 1;

    return codeword.substr(codeword.length() - degree);
}

int main() {

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed." << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5000);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server,
             sizeof(server)) == SOCKET_ERROR) {

        cout << "Binding failed. Check port 5000." << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "CRC Receiver Started." << endl;
    cout << "Generator Polynomial: " << GENERATOR << endl;
    cout << "Waiting for data..." << endl;

    while (true) {

        char buffer[2048] = {};

        sockaddr_in sender{};
        int senderLen = sizeof(sender);

        int n = recvfrom(serverSocket, buffer,
                         sizeof(buffer) - 1, 0,
                         (sockaddr*)&sender, &senderLen);

        if (n == SOCKET_ERROR) {
            cout << "Error receiving data." << endl;
            continue;
        }

        string receivedCodeword(buffer, n);

        cout << "\nReceived Codeword: "
             << receivedCodeword << endl;

        // Validate received binary data
        bool validBinary = !receivedCodeword.empty(); //if the received codeword contains something, validBinary initially becomes true

        for (char bit : receivedCodeword) {
            if (bit != '0' && bit != '1') {
                validBinary = false;
                break;
            }
        }

        if (!validBinary ||
            receivedCodeword.length() < GENERATOR.length()) {

            cout << "Invalid codeword." << endl;

            sendto(serverSocket, "NACK", 4, 0,
                   (sockaddr*)&sender, senderLen);

            continue;
        }

        // Check CRC
        string remainder = calculateRemainder(receivedCodeword);

        cout << "Calculated Remainder: "
             << remainder << endl;

        bool noError = true;

        for (char bit : remainder) {
            if (bit != '0') {
                noError = false;
                break;
            }
        }

        if (noError) {

            cout << "CRC Verification Successful." << endl;
            cout << "No transmission error detected." << endl;

            int degree = (int)GENERATOR.length() - 1;

            string dataword = receivedCodeword.substr(
                0, receivedCodeword.length() - degree
            );

            cout << "Correct Dataword: " << dataword << endl;

            sendto(serverSocket, "ACK", 3, 0,
                   (sockaddr*)&sender, senderLen);
        }
        else {

            cout << "CRC Verification Failed!" << endl;
            cout << "Transmission error detected." << endl;
            cout << "Requesting retransmission..." << endl;

            sendto(serverSocket, "NACK", 4, 0,
                   (sockaddr*)&sender, senderLen);
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
