
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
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
        cout << "Invalid number of frames." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int expectedSequence = 0;
    int lastSequence = -1;
    int lastFrameNo = 0;
    int receivedCount = 0;

    cout << "\nReceiver started." << endl;
    cout << "Waiting for frames..." << endl;

    while (receivedCount < n) {

        char buffer[100] = {};
        sockaddr_in sender{};
        int senderLen = sizeof(sender);

        int bytes = recvfrom(
            sock, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&sender, &senderLen
        );

        if (bytes <= 0)
            continue;

        buffer[bytes] = '\0';

        int sequence, frameNo;

        if (sscanf(buffer, "DATA|%d|%d",
                   &sequence, &frameNo) != 2)
            continue;

        cout << "\nReceived Frame " << frameNo
             << " | Sequence: " << sequence << endl;

        if (sequence == expectedSequence &&
            frameNo == receivedCount + 1) {

            cout << "Frame accepted." << endl;

            receivedCount++;

            lastSequence = sequence;
            lastFrameNo = frameNo;

            expectedSequence = expectedSequence ^ 1;

        }
        else if (sequence == lastSequence &&
                 frameNo == lastFrameNo) {

            cout << "Duplicate frame discarded."
                 << endl;
        }
        else {
            cout << "Unexpected frame discarded."
                 << endl;
            continue;
        }

        // Send ACK for the accepted frame
        string ack = "ACK|" + to_string(sequence)
                     + "|" + to_string(frameNo);

        sendto(sock, ack.c_str(), (int)ack.length(), 0,
               (sockaddr*)&sender, senderLen);

        cout << "Sent: " << ack << endl;
    }

    cout << "\nAll frames received successfully."
         << endl;

    closesocket(sock);
    WSACleanup();

    return 0;
}
