
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <cstdio>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#pragma pack(push, 1) //reminds compiler to use 1 byte packing, minimizing padding
struct Packet { //packet is a unit of data transmitted from one device or program to another over a network
    uint8_t type;       // 1=DATA, 2=ACK, 3=END, 4=END_ACK, 5=START, 6=START_ACK
    uint32_t seq; //store sequence number
    uint32_t total; //stores total number of frames
    char data[64]; // stores actual frame messges
};
#pragma pack(pop) //restores previous packing 

const int WINDOW_SIZE = 4;
const int TIMEOUT_MS = 1000;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in localAddr{}, receiverAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(4000);
    localAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&localAddr, sizeof(localAddr)) == SOCKET_ERROR) {
        cout << "Bind failed.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    receiverAddr.sin_family = AF_INET;
    receiverAddr.sin_port = htons(5000);
    inet_pton(AF_INET, "127.0.0.1", &receiverAddr.sin_addr);

    int totalFrames, lostFrame;

    cout << "Enter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0 || totalFrames > 1000) {
        cout << "Enter a frame count between 1 and 1000.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Enter frame number to lose (0 to "
         << totalFrames - 1 << "): ";
    cin >> lostFrame;

    if (lostFrame < -1 || lostFrame >= totalFrames) {
        cout << "Invalid frame number.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\nWindow size: " << WINDOW_SIZE << "\n";
    cout << "Total frames: " << totalFrames << "\n";
    cout << "Frame selected for loss: ";

    if (lostFrame == -1)
        cout << "None\n";
    else
        cout << lostFrame << "\n";

    // Inform receiver about the transfer.
    Packet start{}; //creates a variable of type packet, initializing all members to zero
    start.type = 5;  // shows that data transmission is starting
    start.total = htonl(totalFrames); //stores total number of frames

    bool started = false; //verifies whether the receiver has confirmed that it is ready

    cout << "\nWaiting for receiver...\n";

    while (!started) { //means started is false, loop continues until the receiver responds 
        sendto(sock, (char*)&start, sizeof(start), 0,
               (sockaddr*)&receiverAddr, sizeof(receiverAddr));

        fd_set readSet; //creates set of socket
        FD_ZERO(&readSet); //clears the set 
        FD_SET(sock, &readSet); ////adds socket to set

        timeval tv{}; //used to create timeout of one second 
        tv.tv_sec = 1;

        if (select(0, &readSet, nullptr, nullptr, &tv) > 0) {
            Packet reply{};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int n = recvfrom(sock, (char*)&reply, sizeof(reply), 0,
                             (sockaddr*)&from, &fromLen);

            if (n >= 1 && reply.type == 6) {
                started = true;
                cout << "Receiver ready!\n";
            }
        }
    }

    vector<bool> acked(totalFrames, false);
    vector<bool> sent(totalFrames, false);
    vector<bool> dropped(totalFrames, false);

    vector<chrono::steady_clock::time_point> lastSent(totalFrames); // vector of totalFrames timestamps

    int base = 0;
    int nextFrame = 0;

    cout << "\nStarting Selective Repeat transmission...\n\n";

    while (base < totalFrames) {

        // Send frames within the sender window.
        while (nextFrame < totalFrames &&
               nextFrame < base + WINDOW_SIZE) {

            Packet p{};
            p.type = 1;
            p.seq = htonl(nextFrame);

            string message = "Frame " + to_string(nextFrame);
            snprintf(p.data, sizeof(p.data), "%s", message.c_str()); // %s tells that data is of string type 

            if (nextFrame == lostFrame && !dropped[nextFrame]) {
                cout << "Simulating loss of Frame "
                     << nextFrame << " (first transmission).\n";

                dropped[nextFrame] = true;
            }
            else {
                sendto(sock, (char*)&p, sizeof(p), 0,
                       (sockaddr*)&receiverAddr, sizeof(receiverAddr));

                cout << "Sent Frame " << nextFrame << "\n";
            }

            sent[nextFrame] = true;
            lastSent[nextFrame] = chrono::steady_clock::now();
            nextFrame++;
        }

        // Receive individual ACKs.
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);

        timeval tv{};
        tv.tv_usec = 200000;

        if (select(0, &readSet, nullptr, nullptr, &tv) > 0) {
            Packet ack{};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int n = recvfrom(sock, (char*)&ack, sizeof(ack), 0,
                             (sockaddr*)&from, &fromLen);

            if (n >= 5 && ack.type == 2) {
                int seq = ntohl(ack.seq);

                if (seq >= base && seq < totalFrames && !acked[seq]) {
                    acked[seq] = true;
                    cout << "Received ACK for Frame " << seq << "\n";
                }
            }
        }

        // Check timeout for every outstanding frame.
        auto now = chrono::steady_clock::now(); //chrono is used to measure time accurately, now gets current time 

        for (int i = base; i < nextFrame; i++) {
            if (sent[i] && !acked[i] &&
                chrono::duration_cast<chrono::milliseconds>(
                    now - lastSent[i]).count() >= TIMEOUT_MS) { //checks if timeout

                Packet p{};
                p.type = 1;
                p.seq = htonl(i);

                string message = "Frame " + to_string(i);
                snprintf(p.data, sizeof(p.data), "%s", message.c_str());

                sendto(sock, (char*)&p, sizeof(p), 0,
                       (sockaddr*)&receiverAddr, sizeof(receiverAddr));

                cout << "Timeout! Retransmitting only Frame "
                     << i << "\n";

                lastSent[i] = chrono::steady_clock::now(); //records the time at which a frame is sent, after the duplicate frame is sent
            }
        }

        // Slide sender window.
        while (base < totalFrames && acked[base]) {
            base++;
        }
    }

    // Send END packet and wait for END ACK.
    Packet endPacket{};
    endPacket.type = 3;

    bool endAckReceived = false;

    while (!endAckReceived) {
        sendto(sock, (char*)&endPacket, sizeof(endPacket), 0,
               (sockaddr*)&receiverAddr, sizeof(receiverAddr));

        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);

        timeval tv{};
        tv.tv_sec = 1;

        if (select(0, &readSet, nullptr, nullptr, &tv) > 0) {
            Packet reply{};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int n = recvfrom(sock, (char*)&reply, sizeof(reply), 0,
                             (sockaddr*)&from, &fromLen);

            if (n >= 1 && reply.type == 4)
                endAckReceived = true;
        }
    }

    cout << "\nAll " << totalFrames
         << " frames transmitted successfully!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
