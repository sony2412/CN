
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#pragma pack(push, 1)
struct Packet {
    uint8_t type;
    uint32_t seq;
    uint32_t total;
    char data[64];
};
#pragma pack(pop)

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in receiverAddr{};
    receiverAddr.sin_family = AF_INET;
    receiverAddr.sin_port = htons(5000);
    receiverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&receiverAddr,
             sizeof(receiverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Selective Repeat Receiver started on port 5000.\n";
    cout << "Waiting for sender...\n";

    vector<bool> received;
    vector<string> buffer;

    int totalFrames = 0;
    int expected = 0;

    sockaddr_in senderAddr{};
    int senderLen = sizeof(senderAddr);

    while (true) {
        Packet p{};

        int n = recvfrom(sock, (char*)&p, sizeof(p), 0,
                         (sockaddr*)&senderAddr, &senderLen); // n > 0 number of bytes received, n == 0 no data

        if (n == SOCKET_ERROR || n < 1)
            continue; //if any error skip current iteration and move to next one

        // Receive transfer configuration.
        if (p.type == 5 && n >= 5) { //5 is start
            totalFrames = ntohl(p.total); //converts the total number of frames from network byte order to host byte order

            if (totalFrames <= 0 || totalFrames > 1000)
                continue; //if received frasmes is invalide then skip 

            received.assign(totalFrames, false);
            buffer.assign(totalFrames, "");

            expected = 0;

            Packet reply{};
            reply.type = 6;

            sendto(sock, (char*)&reply, sizeof(reply), 0,
                   (sockaddr*)&senderAddr, senderLen);

            cout << "\nTransfer initialized.\n";
            cout << "Total frames: " << totalFrames << "\n";
            cout << "Waiting for data frames...\n\n";
            continue;
        }

        if (totalFrames == 0)
            continue;

        // Handle end of transmission.
        if (p.type == 3) {
            bool allReceived = true;

            for (bool value : received) {
                if (!value) {
                    allReceived = false;
                    break;
                }
            }

            if (allReceived) {
                Packet reply{};
                reply.type = 4;

                sendto(sock, (char*)&reply, sizeof(reply), 0,
                       (sockaddr*)&senderAddr, senderLen);

                cout << "\nAll frames received successfully!\n";
                cout << "END ACK sent to sender.\n";
                break;
            }

            cout << "END received, but some frames are missing.\n";
            continue;
        }

        if (p.type != 1 || n < 5)
            continue; //if the packet doesn't contain data it is ignored

        int seq = ntohl(p.seq); //extracts the sequence number

        if (seq < 0 || seq >= totalFrames)
            continue;

        cout << "Received Frame " << seq << "\n";

        // Buffer incoming frame.
        if (!received[seq]) {
            received[seq] = true;
            buffer[seq] = p.data;
        }
        else {
            cout << "Duplicate Frame " << seq
                 << " discarded.\n";
        }

        // Send individual ACK.
        Packet ack{};
        ack.type = 2;
        ack.seq = htonl(seq);

        sendto(sock, (char*)&ack, sizeof(ack), 0,
               (sockaddr*)&senderAddr, senderLen);

        cout << "Sent ACK for Frame " << seq << "\n";

        // Deliver frames in correct order.
        while (expected < totalFrames && received[expected]) {
            cout << "Delivered: " << buffer[expected] << "\n";
            expected++;
        }
    }

    closesocket(sock);
    WSACleanup();

    cout << "Receiver stopped.\n";
    return 0;
}
