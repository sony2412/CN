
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

    // Sender address
    sockaddr_in local{};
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

    // Set timeout to 3 seconds
    DWORD timeout = 3000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    int n, lostFrame;

    cout << "Enter total number of frames: ";
    cin >> n;

    cout << "Enter frame number to lose (0 for no loss): ";
    cin >> lostFrame;

    if (n <= 0 || lostFrame < 0 || lostFrame > n) {
        cout << "Invalid input." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int sequence = 0;
    int maxRetries = 5;

    for (int frameNo = 1; frameNo <= n; frameNo++) {

        string frame = "DATA|" + to_string(sequence)
                       + "|" + to_string(frameNo);

        bool acknowledged = false;
        bool simulateLoss = (frameNo == lostFrame);

        for (int attempt = 1; attempt <= maxRetries; attempt++) {

            cout << "\nSending Frame " << frameNo
                 << " | Sequence: " << sequence
                 << " | Attempt: " << attempt << endl;

            // Simulate loss only on the first attempt
            if (simulateLoss) {
                cout << "Frame " << frameNo
                     << " is LOST!" << endl;
                simulateLoss = false;
            }
            else {
                sendto(sock, frame.c_str(),
                       (int)frame.length(), 0,
                       (sockaddr*)&receiver,
                       sizeof(receiver));
            }

            char buffer[100] = {};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int received = recvfrom(
                sock, buffer, sizeof(buffer) - 1, 0,
                (sockaddr*)&from, &fromLen
            );

            if (received > 0) {
                buffer[received] = '\0';
                string ack(buffer);

                cout << "Received: " << ack << endl;

                string expectedACK =
                    "ACK|" + to_string(sequence)
                    + "|" + to_string(frameNo);

                if (ack == expectedACK) {
                    cout << "ACK received successfully."
                         << endl;
                    acknowledged = true;
                    break;
                }
            }
            else {
                cout << "Timeout! Retransmitting frame..."
                     << endl;
            }
        }

        if (!acknowledged) {
            cout << "Maximum retries reached. "
                 << "Transmission failed." << endl;
            break;
        }

        // Alternate sequence number: 0 -> 1 -> 0
        sequence = sequence ^ 1;
    }

    if (sequence == (n % 2)) {
        cout << "\nAll frames transmitted successfully."
             << endl;
    }

    closesocket(sock);
    WSACleanup();

    return 0;
}
