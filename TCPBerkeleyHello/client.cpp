
#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

#define PORT 5000
#define BUFFER_SIZE 1024

// Send all bytes
bool sendAll(SOCKET s, const char* data, int length) {
    int total = 0;

    while (total < length) {
        int n = send(s, data + total, length - total, 0);

        if (n == SOCKET_ERROR || n == 0)
            return false;

        total += n;
    }

    return true;
}

// Receive exact bytes
bool recvAll(SOCKET s, char* data, int length) {
    int total = 0;

    while (total < length) {
        int n = recv(s, data + total, length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

bool sendU32(SOCKET s, uint32_t value) {
    uint32_t net = htonl(value);
    return sendAll(s, reinterpret_cast<char*>(&net), 4);
}

bool recvU32(SOCKET s, uint32_t& value) {
    uint32_t net;

    if (!recvAll(s, reinterpret_cast<char*>(&net), 4))
        return false;

    value = ntohl(net);
    return true;
}

bool sendU64(SOCKET s, uint64_t value) {
    unsigned char bytes[8];

    for (int i = 0; i < 8; i++)
        bytes[i] = (value >> (56 - 8 * i)) & 0xFF;

    return sendAll(s, reinterpret_cast<char*>(bytes), 8);
}

bool recvU64(SOCKET s, uint64_t& value) {
    unsigned char bytes[8];

    if (!recvAll(s, reinterpret_cast<char*>(bytes), 8))
        return false;

    value = 0;

    for (int i = 0; i < 8; i++)
        value = (value << 8) | bytes[i];

    return true;
}

bool sendString(SOCKET s, const string& str) {
    if (str.size() > UINT32_MAX)
        return false;

    return sendU32(s, static_cast<uint32_t>(str.size())) &&
           sendAll(s, str.data(), static_cast<int>(str.size()));
}

bool recvString(SOCKET s, string& str) {
    uint32_t length;

    if (!recvU32(s, length) || length > 4096)
        return false;

    str.resize(length);

    return recvAll(s, str.data(), static_cast<int>(length));
}

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr{};

    char buffer[BUFFER_SIZE];

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Configure server IP
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    // Localhost for same computer
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

    // Receive Hello
    string message;

    if (recvString(clientSocket, message))
        cout << "Server says: " << message << endl;
    else {
        cout << "Server message reception failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send Hello
    message = "Hello from Client!";

    if (!sendString(clientSocket, message)) {
        cout << "Hello message sending failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Hello message sent!\n";

    // Ask which file to send
    string fileName;

    cout << "\nEnter the name or path of the file to send: ";
    getline(cin, fileName);

    ifstream file(fileName, ios::binary);

    if (!file) {
        cout << "File not found!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Get file size
    uint64_t fileSize = fs::file_size(fileName);

    // Send filename and file size
    string transferName = fs::path(fileName).filename().string();

    if (!sendString(clientSocket, transferName) ||
        !sendU64(clientSocket, fileSize)) {
        cout << "File information sending failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nSending file: " << transferName << endl;
    cout << "File size: " << fileSize << " bytes\n";

    // Send file contents
    uint64_t totalSent = 0;

    while (file.read(buffer, BUFFER_SIZE) ||
           file.gcount() > 0) {

        int bytesRead = static_cast<int>(file.gcount());

        if (!sendAll(clientSocket, buffer, bytesRead)) {
            cout << "File transfer failed\n";
            break;
        }

        totalSent += bytesRead;
    }

    file.close();

    if (totalSent == fileSize)
        cout << "File sent successfully!\n";
    else
        cout << "File transfer incomplete!\n";

    // Close connection
    shutdown(clientSocket, SD_SEND);
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
