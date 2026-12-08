
#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;
namespace fs = std::filesystem;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 5000;
const int CHUNK_SIZE = 1000;

uint32_t get32(const char* p) {
    uint32_t x;
    memcpy(&x, p, 4); //copies 4 byte integers from recevied packet 
    return ntohl(x); //converts in to host byte order
}

uint64_t get64(const char* p) { //used to read the file size. 
    uint64_t x = 0;

    for (int i = 0; i < 8; i++) //reconstructs 64 bit integer from 8 bytes 
        x = (x << 8) | (unsigned char)p[i];

    return x;
}

void sendAck(SOCKET s, sockaddr_in& addr,
             int addrLen, uint32_t seq) {
    char ack[5]; // 1 for ack, 4 for seq number of the frame to acknowledged
    ack[0] = 'A';

    uint32_t net = htonl(seq);
    memcpy(ack + 1, &net, 4); //copies 4 bytes of seq 

    sendto(s, ack, 5, 0,
           (sockaddr*)&addr, addrLen);
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    SOCKET serverSocket =
        socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket,
             (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    fs::create_directories("received_files");

    cout << "UDP File Receiver Started\n";
    cout << "Waiting for sender...\n";

    for (int fileNo = 1; fileNo <= 4; fileNo++) {

        sockaddr_in clientAddr{};
        int addrLen = sizeof(clientAddr);

        char packet[1200];
        string filename;
        uint64_t fileSize = 0;
        uint32_t expected = 1; //expected sequence number of next data packet
        bool metadataReceived = false; //checks if metadata (info about the file that sender sends before sending the file) is arrived

        //metadata format: 0 - M identifier, 1-4 seq number, 5-6 filename length, 7-14 file size, 15 onwards filename

        // Receive file metadata
        while (!metadataReceived) { //keep receiving packet until metadata is received

            int n = recvfrom(serverSocket, packet,
                sizeof(packet), 0,
                (sockaddr*)&clientAddr, &addrLen);

            if (n < 0 || n < 15 || packet[0] != 'M') // 15 is min metadata header, M is metadata identifier
                continue;

            uint32_t seq = get32(packet + 1); //reads seq number from 1-4 

            if (seq != 0)
                continue;

            uint16_t nameLen;
            memcpy(&nameLen, packet + 5, 2); //copies filename length
            nameLen = ntohs(nameLen);

            if (nameLen == 0 || nameLen > 255 ||
                n != 15 + nameLen) //15+namelen because metadata header is 15 and + the size of filename must be equal to the size of packet
                continue;

            fileSize = get64(packet + 7);

            filename.assign(packet + 15, nameLen); //assigns file name from packet
            filename =
                fs::path(filename).filename().string(); //store filename in the form of string

            if (filename.empty())
                continue;

            metadataReceived = true;
            sendAck(serverSocket, clientAddr,
                    addrLen, 0); //send ack to acknowledged metadata
        }

        string outputPath = "received_files/" + filename; //create destination path
        ofstream out(outputPath, ios::binary);

        if (!out) {
            cout << "Cannot create file\n";
            break;
        }

        cout << "\nReceiving: " << filename << endl;

        // Receive file data
        while (true) {

            int n = recvfrom(serverSocket, packet,
                sizeof(packet), 0,
                (sockaddr*)&clientAddr, &addrLen);

            if (n < 5) // n is the size of packet header, 1 byte of identifie 4 for seq number
                continue;

            char type = packet[0];
            uint32_t seq = get32(packet + 1);

            if (type == 'D') { //D is the identifier of data 

                if (seq == expected) {

                    int dataSize = n - 5; //removes identifier and sequences to store the size of data 

                    if (dataSize <= 0 ||
                        dataSize > CHUNK_SIZE ||
                        (uint64_t)dataSize > fileSize)
                        continue;

                    out.write(packet + 5, dataSize);

                    if (!out) {
                        cout << "File writing failed\n";
                        break;
                    }

                    fileSize -= dataSize;
                    expected++;
                }

                // ACK accepted packets and duplicates
                if (seq < expected) {
                    sendAck(serverSocket, clientAddr,
                            addrLen, seq);
                }
            }

            else if (type == 'E' &&
                     seq == expected &&
                     fileSize == 0) {

                out.close();

                sendAck(serverSocket, clientAddr,
                        addrLen, seq);

                cout << "File received successfully: "
                     << filename << endl;

                break;
            }
        }
    }

    cout << "\nAll four files processed.\n";

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
