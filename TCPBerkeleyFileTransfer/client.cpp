
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;
namespace fs = std::filesystem;

#pragma comment(lib, "ws2_32.lib")

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;

    while (total < size) {
        int n = send(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }

    return true;
}

bool recvAll(SOCKET s, char* data, int size) {
    int total = 0;

    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }

    return true;
}

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);

    // Use 127.0.0.1 for same-computer testing.
    // For another computer, enter the server's LAN IP.
    inet_pton(AF_INET, "127.0.0.1",
              &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to File Transfer Server!\n";

    string filepath;

    cout << "\nEnter audio/video file path: ";
    cin >> ws;
    getline(cin, filepath);

    if (!fs::exists(filepath) || !fs::is_regular_file(filepath)) {
        cout << "File not found!\n";
        goto cleanup;
    }

    {
        ifstream file(filepath, ios::binary);

        if (!file) {
            cout << "Cannot open file\n";
            goto cleanup;
        }

        string filename = fs::path(filepath).filename().string();

        if (filename.empty() || filename.size() > 255) {
            cout << "Invalid filename\n";
            goto cleanup;
        }

        uint64_t fileSize = fs::file_size(filepath);

        // Send filename length
        uint32_t nameLengthNet = htonl((uint32_t)filename.size());

        if (!sendAll(clientSocket, (char*)&nameLengthNet, 4))
            goto cleanup;

        // Send filename
        if (!sendAll(clientSocket, filename.data(),
                     (int)filename.size()))
            goto cleanup;

        // Convert file size to network byte order
        unsigned char sizeBytes[8];

        for (int i = 0; i < 8; i++) {
            sizeBytes[7 - i] =
                (unsigned char)(fileSize >> (i * 8));
        }

        if (!sendAll(clientSocket, (char*)sizeBytes, 8))
            goto cleanup;

        // Send file contents in chunks
        char buffer[4096];
        uint64_t sent = 0;

        cout << "\nSending file: " << filename << endl;

        while (file && sent < fileSize) {
            int chunk = (int)min(
                (uint64_t)sizeof(buffer), fileSize - sent);

            file.read(buffer, chunk);
            int bytesRead = (int)file.gcount();

            if (bytesRead <= 0 ||
                !sendAll(clientSocket, buffer, bytesRead)) {
                cout << "File transfer failed\n";
                goto cleanup;
            }

            sent += bytesRead;
        }

        if (sent != fileSize) {
            cout << "File transfer incomplete\n";
            goto cleanup;
        }

        cout << "\nFile sent successfully!\n";
        cout << "Total bytes sent: " << sent << endl;
    }

cleanup:
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
