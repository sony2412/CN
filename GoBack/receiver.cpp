
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdio>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5000);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&server, sizeof(server))
        == SOCKET_ERROR) {
        cout << "Receiver bind failed." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int n;

    cout << "Enter total number of frames: ";
    cin >> n;

    if (n <= 0) {
        cout << "Invalid input." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int expectedFrame = 1;

    cout << "\nReceiver started." << endl;
    cout << "Waiting for frames..." << endl;

    while (expectedFrame <= n) {

        char buffer[100] = {};

        sockaddr_in sender{};
        int senderLen = sizeof(sender);

        int received = recvfrom(
            sock, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&sender, &senderLen
        );

        if (received <= 0)
            continue;

        buffer[received] = '\0';

        int frameNo = -1;

        if (sscanf(buffer, "DATA|%d", &frameNo) != 1)
            continue;

        cout << "\nReceived Frame: "
             << frameNo << endl;

        if (frameNo == expectedFrame) {

            cout << "Frame accepted." << endl;

            expectedFrame++;
        }
        else {
            cout << "Out-of-order frame discarded."
                 << endl;
        }

        // Cumulative ACK for last correctly received frame
        int ackNo = expectedFrame - 1;

        string ack = "ACK|" + to_string(ackNo);

        sendto(sock, ack.c_str(),
               (int)ack.length(), 0,
               (sockaddr*)&sender, senderLen);

        cout << "Sent cumulative ACK: "
             << ackNo << endl;
    }

    cout << "\nAll frames received successfully."
         << endl;

    closesocket(sock);
    WSACleanup();

    return 0;
}
