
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

    // Bind sender to port 4000
    sockaddr_in local{}; //binded sender to port 4000 because this program needs to receive ACKs on a known local port
    local.sin_family = AF_INET;
    local.sin_port = htons(4000);
    local.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&local, sizeof(local))
        == SOCKET_ERROR) {
        cout << "Sender bind failed." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Receiver address
    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(5000);

    string ip;
    cout << "Enter receiver IP: ";
    cin >> ip;

    if (inet_pton(AF_INET, ip.c_str(),
                  &receiver.sin_addr) != 1) {
        cout << "Invalid IP address." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Timeout = 3 seconds
    DWORD timeout = 3000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    int n, windowSize, lostFrame;

    cout << "Enter total number of frames: ";
    cin >> n;

    cout << "Enter sender window size: ";
    cin >> windowSize;

    cout << "Enter frame number to lose (0 for no loss): ";
    cin >> lostFrame;

    if (n <= 0 || windowSize <= 0 ||
        windowSize > n || lostFrame < 0 ||
        lostFrame > n) {
        cout << "Invalid input." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int base = 1; //oldest unacknowledged frame, set to 1 because no frame has been acknowledged yet
    int nextFrame = 1; //next frame to be transmitted

    bool lossSimulated = false;
    bool transmissionFailed = false;

    while (base <= n) { //n is total number of frame

        // Send frames within the current window
        while (nextFrame < base + windowSize &&
               nextFrame <= n) { //sends frame that fit inside the current sender window

            string frame =
                "DATA|" + to_string(nextFrame);

            cout << "\nSending Frame "
                 << nextFrame << endl;

            // Simulate loss only once
            if (nextFrame == lostFrame &&
                !lossSimulated) {

                cout << "Frame " << nextFrame
                     << " is LOST!" << endl;

                lossSimulated = true;
            }
            else {
                sendto(sock, frame.c_str(),
                       (int)frame.length(), 0,
                       (sockaddr*)&receiver,
                       sizeof(receiver));
            }

            nextFrame++;
        }

        // Wait for cumulative ACK
        char buffer[100] = {};
        sockaddr_in from{}; //stores the receiver's address
        int fromLen = sizeof(from);

        int received = recvfrom(
            sock, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&from, &fromLen
        );

        if (received > 0) {
            buffer[received] = '\0';

            int ackNo = -1;

            if (sscanf(buffer, "ACK|%d", &ackNo) == 1) { //sscanf reads formatted inforamtion from a string

                cout << "Received cumulative ACK: "
                     << ackNo << endl;

                if (ackNo >= base && ackNo < nextFrame) {
                    base = ackNo + 1;
                }
            }
        }
        else {
            cout << "\nTimeout occurred!" << endl;
            cout << "Go back to frame " << base
                 << " and retransmit outstanding frames."
                 << endl;

            // Retransmit from the oldest unacknowledged frame
            nextFrame = base;
        }
    }

    if (base > n) {
        cout << "\nAll frames transmitted successfully."
             << endl;
    }

    closesocket(sock);
    WSACleanup();

    return 0;
}
