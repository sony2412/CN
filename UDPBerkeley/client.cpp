
#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;
namespace fs = std::filesystem;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 5000;
const int CHUNK_SIZE = 1000;
const int TIMEOUT_MS = 1000;
const int MAX_RETRIES = 10;

void put32(char* p, uint32_t x) {
    x = htonl(x);
    memcpy(p, &x, 4);
}

void put64(char* p, uint64_t x) {
    for (int i = 7; i >= 0; i--) {
        p[i] = (char)(x & 0xFF);
        x >>= 8;
    }
}

bool waitAck(SOCKET s, uint32_t expected) {
    char ack[100];

    for (int i = 0; i < MAX_RETRIES; i++) {

        sockaddr_in from{};
        int fromLen = sizeof(from);

        int n = recvfrom(s, ack, sizeof(ack), 0,
            (sockaddr*)&from, &fromLen);

        if (n == 5 && ack[0] == 'A') {
            uint32_t seq;
            memcpy(&seq, ack + 1, 4); //copies sequence number is ack is received

            if (ntohl(seq) == expected)
                return true;
        }

        if (n == SOCKET_ERROR &&
            WSAGetLastError() != WSAETIMEDOUT)
            return false;
    }

    return false;
}

bool sendReliable(SOCKET s, sockaddr_in& server,
                  const char* packet, int length,
                  uint32_t seq) {

    for (int attempt = 0; attempt < MAX_RETRIES; attempt++) {

        int sent = sendto(s, packet, length, 0,
            (sockaddr*)&server, sizeof(server));

        if (sent == SOCKET_ERROR)
            return false;

        if (waitAck(s, seq))
            return true;

        cout << "Timeout! Retransmitting packet "
             << seq << endl;
    }

    return false;
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    SOCKET clientSocket =
        socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Set acknowledgment timeout
    DWORD timeout = TIMEOUT_MS;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
        (char*)&timeout, sizeof(timeout));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    // Same computer: localhost
    inet_pton(AF_INET, "127.0.0.1",
              &serverAddr.sin_addr);

    string categories[4] = {
        "Script file",
        "Text file",
        "Audio file",
        "Video file"
    };

    for (int fileNo = 0; fileNo < 4; fileNo++) {

        string filepath;

        cout << "\nEnter " << categories[fileNo]
             << " path: ";

        getline(cin >> ws, filepath);

        if (!fs::exists(filepath) ||
            !fs::is_regular_file(filepath)) {
            cout << "File not found!\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        ifstream file(filepath, ios::binary);

        if (!file) {
            cout << "Cannot open file\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        string filename =
            fs::path(filepath).filename().string();

        if (filename.empty() || filename.size() > 255) {
            cout << "Invalid filename\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        uint64_t fileSize = fs::file_size(filepath);

        // Prepare metadata packet
        char meta[300];

        meta[0] = 'M';
        put32(meta + 1, 0);

        uint16_t nameLen =
            htons((uint16_t)filename.size());

        memcpy(meta + 5, &nameLen, 2);
        put64(meta + 7, fileSize);

        memcpy(meta + 15,
               filename.data(), filename.size());

        int metaLength = 15 + (int)filename.size();

        cout << "\nSending: " << filename << endl;

        // Send metadata reliably
        if (!sendReliable(clientSocket, serverAddr,
                          meta, metaLength, 0)) {
            cout << "Metadata transfer failed\n";
            break;
        }

        char packet[1005];
        char buffer[CHUNK_SIZE];

        uint32_t seq = 1;
        uint64_t totalSent = 0;
        bool failed = false;

        // Send file data
        while (totalSent < fileSize) {

            int chunk = (int)min(
                (uint64_t)CHUNK_SIZE,
                fileSize - totalSent);

            file.read(buffer, chunk);

            int bytesRead = (int)file.gcount();

            if (bytesRead != chunk) {
                failed = true;
                break;
            }

            packet[0] = 'D';
            put32(packet + 1, seq);

            memcpy(packet + 5, buffer, bytesRead);

            if (!sendReliable(clientSocket, serverAddr,
                              packet, bytesRead + 5, seq)) {
                failed = true;
                break;
            }

            totalSent += bytesRead;
            seq++;
        }

        if (failed) {
            cout << "File transfer failed\n";
            break;
        }

        // End-of-file packet
        char endPacket[5];

        endPacket[0] = 'E';
        put32(endPacket + 1, seq);

        if (!sendReliable(clientSocket, serverAddr,
                          endPacket, 5, seq)) {
            cout << "Final ACK not received\n";
            break;
        }

        cout << "File sent successfully: "
             << filename << endl;

        cout << "Bytes transferred: "
             << totalSent << endl;
    }

    cout << "\nTransfer process completed.\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
