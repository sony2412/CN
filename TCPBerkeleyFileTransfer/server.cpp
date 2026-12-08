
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

bool recvAll(SOCKET s, char* data, int size) {
    int total = 0;

    while (total < size) {
        int n = recv(s, data + total, size - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;

    while (total < size) {
        int n = send(s, data + total, size - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

bool receiveFile(SOCKET clientSocket) {

    uint32_t nameLengthNet = 0; //stores filename length
    uint64_t fileSizeNet = 0; //stores file size 

    // Receive filename length
    if (!recvAll(clientSocket,
                 (char*)&nameLengthNet, 4)) { //recvAll write incoming 4 bytes directly into the variable's memory
        cout << "Filename length not received\n";
        return false;
    }

    uint32_t nameLength = ntohl(nameLengthNet); //converts network's 32 bit to computers default byte order
    //different computers can store integers in different byte orders 
    if (nameLength == 0 || nameLength > 255) {
        cout << "Invalid filename length\n";
        return false;
    }

    // Receive filename
    string filename(nameLength, '\0'); //creates a string namelength charactes, initially filled with '\0'

    if (!recvAll(clientSocket,
                 &filename[0], nameLength)) { //check to receive actual file name, filename[0] address of first character and namelength specifies how many bytes to receive
        cout << "Filename not received\n";
        return false;
    }

    // Receive file size
    if (!recvAll(clientSocket,
                 (char*)&fileSizeNet, 8)) { //receives the size of files, exactly 8 bytes (since uint64 occupies 8 bytes)
        cout << "File size not received\n";
        return false;
    }

    // Convert network byte order to host byte order
    uint64_t fileSize = 0; //to store actual size of file

    unsigned char* bytes =
        (unsigned char*)&fileSizeNet; //converts the address of fileSizeNet to unsigned character pointer

    for (int i = 0; i < 8; i++) {
        fileSize = (fileSize << 8) | bytes[i];
    }

    // Extract only filename
    filename = fs::path(filename).filename().string();

    if (filename.empty()) {
        cout << "Invalid filename\n";
        return false;
    }

    // Create destination folder
    fs::create_directories("received_files");

    string outputPath = "received_files/" + filename;

    ofstream out(outputPath, ios::binary);

    if (!out) {
        cout << "Cannot create output file\n";
        return false;
    }

    // Receive file contents
    char buffer[4096];
    uint64_t received = 0;

    while (received < fileSize) {

        int chunk = (int)min(
            (uint64_t)sizeof(buffer),
            fileSize - received
        );

        int n = recv(clientSocket, buffer, chunk, 0);

        if (n <= 0) {
            cout << "File transfer interrupted\n";
            out.close();
            fs::remove(outputPath);
            return false;
        }

        out.write(buffer, n);

        if (!out) {
            cout << "File writing failed\n";
            out.close();
            fs::remove(outputPath);
            return false;
        }

        received += n;
    }

    out.close();

    cout << "\nFile received successfully!\n";
    cout << "Filename: " << filename << endl;
    cout << "Size: " << received << " bytes\n";
    cout << "Saved at: " << outputPath << endl;

    return true;
}

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;

    sockaddr_in serverAddr, clientAddr;

    int clientSize = sizeof(clientAddr);

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Configure server
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket,
             (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Bind failed\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // Listen
    listen(serverSocket, 5);

    cout << "File Transfer Server Started...\n";
    cout << "Waiting for client...\n";

    // Accept client
    clientSocket = accept(
        serverSocket,
        (sockaddr*)&clientAddr,
        &clientSize
    );

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "Client connected!\n";

    // Receive file
    receiveFile(clientSocket);

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}