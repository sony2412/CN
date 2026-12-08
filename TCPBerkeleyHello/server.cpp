
#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem; //creates a shorter name for the filesystem

#define PORT 5000
#define BUFFER_SIZE 1024

// Send all bytes reliably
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

// Receive exact number of bytes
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

// Send a 32-bit integer in network byte order
bool sendU32(SOCKET s, uint32_t value) {
    uint32_t net = htonl(value); //converts integers into network byte using htonl
    return sendAll(s, reinterpret_cast<char*>(&net), 4); //reinterpret_cast converts memory address of net(which is pointer of anothre type into char pointer to send in sendAll)
}

// Receive a 32-bit integer
bool recvU32(SOCKET s, uint32_t& value) {
    uint32_t net;

    if (!recvAll(s, reinterpret_cast<char*>(&net), 4))
        return false;

    value = ntohl(net);
    return true;
}

// Send a 64-bit integer in network byte order
bool sendU64(SOCKET s, uint64_t value) {
    unsigned char bytes[8];

    for (int i = 0; i < 8; i++) //extracts all 8 bytes of the integer
        bytes[i] = (value >> (56 - 8 * i)) & 0xFF; //extracts one byte at a time from the 64 bit integer

    return sendAll(s, reinterpret_cast<char*>(bytes), 8);
}

// Receive a 64-bit integer
bool recvU64(SOCKET s, uint64_t& value) {
    unsigned char bytes[8];

    if (!recvAll(s, reinterpret_cast<char*>(bytes), 8))
        return false;

    value = 0;

    for (int i = 0; i < 8; i++)
        value = (value << 8) | bytes[i];

    return true;
}

//sendstring and receivestring is used to avoid manually sending the string length every time

// Send a string with its length
bool sendString(SOCKET s, const string& str) {
    if (str.size() > UINT32_MAX)
        return false;

    return sendU32(s, static_cast<uint32_t>(str.size())) && //sends string length 
           sendAll(s, str.data(), static_cast<int>(str.size())); //sends the actual string
}

// Receive a string with its length
bool recvString(SOCKET s, string& str) {
    uint32_t length;

    if (!recvU32(s, length) || length > 4096)  //receives the string length
        return false;

    str.resize(length); //allocates enough space for the string 

    return recvAll(s, str.data(), static_cast<int>(length)); //receives that many bytes
}

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr{}, clientAddr{};
    int clientSize = sizeof(clientAddr);

    char buffer[BUFFER_SIZE];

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
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen
    listen(serverSocket, 5);

    cout << "Server listening on port " << PORT << "...\n";

    // Accept client
    clientSocket = accept(serverSocket,
                          (sockaddr*)&clientAddr, &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // Hello exchange
    sendString(clientSocket, "Hello from Server!");

    string message;

    if (recvString(clientSocket, message))
        cout << "Client says: " << message << endl;

    // Receive filename
    string fileName;

    if (!recvString(clientSocket, fileName)) {
        cout << "Filename reception failed\n";
    } else {
        uint64_t fileSize;

        if (!recvU64(clientSocket, fileSize)) {
            cout << "File size reception failed\n";
        } else {
            // Extract filename only
            string safeName = fs::path(fileName).filename().string();

            if (safeName.empty() || safeName == "." ||
                safeName == ".." || fileSize > 1073741824ULL) {
                cout << "Invalid filename or file too large\n";
            } else {
                string outputName = "received_" + safeName;

                ofstream file(outputName, ios::binary); //ofstream used to write data into a file

                if (!file) {
                    cout << "Cannot create received file\n";
                } else {
                    cout << "Receiving file: " << safeName << endl;
                    cout << "File size: " << fileSize << " bytes\n";

                    uint64_t remaining = fileSize; //tracks how many bytes remain

                    while (remaining > 0) {
                        int chunk = static_cast<int>(
                            min<uint64_t>(remaining, BUFFER_SIZE) //selects smaller of two remaining and buffer size , converts the min into integer
                        );

                        if (!recvAll(clientSocket, buffer, chunk)) {
                            cout << "File transfer interrupted\n";
                            break;
                        }

                        file.write(buffer, chunk); //writes the buffer of sizee chunk into file
                        remaining -= chunk;
                    }

                    file.close();

                    if (remaining == 0)
                        cout << "File received successfully: "
                             << outputName << endl;
                    else
                        cout << "Incomplete file received\n";
                }
            }
        }
    }

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
