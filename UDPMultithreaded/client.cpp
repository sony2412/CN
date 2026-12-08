
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

atomic<bool> running(true);

void receiveMessages(SOCKET sock) {
    char buffer[1024];

    while (running) {
        int n = recv(sock, buffer, sizeof(buffer) - 1, 0);

        if (n == SOCKET_ERROR) {
            if (!running) break;
            continue;
        }

        buffer[n] = '\0';
        cout << "\n" << buffer << "\nYou: " << flush;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage: udp_client.exe <name> <local-port>\n";
        return 1;
    }

    string name = argv[1];
    int localPort = stoi(argv[2]);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    sockaddr_in localAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(localPort);
    localAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&localAddr,
             sizeof(localAddr)) == SOCKET_ERROR) {
        cout << "Client bind failed.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // UDP connect sets the default destination; it does not
    // establish a TCP-style connection.
    if (connect(sock, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "UDP setup failed.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    string joinMessage = "JOIN|" + name;
    send(sock, joinMessage.c_str(), (int)joinMessage.size(), 0);

    cout << name << " joined the UDP chat.\n";
    cout << "Type /quit to leave.\n";

    thread receiver(receiveMessages, sock);

    string msg;

    while (running) {
        cout << "You: ";
        if (!getline(cin, msg)) break;

        if (!running) break;

        send(sock, msg.c_str(), (int)msg.size(), 0);

        if (msg == "/quit") {
            running = false;
            break;
        }
    }

    running = false;
    closesocket(sock);
    receiver.join();

    WSACleanup();
    return 0;
}
