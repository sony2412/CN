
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
    string pending;

    while (running) {
        int n = recv(sock, buffer, sizeof(buffer), 0);

        if (n <= 0) {
            running = false;
            cout << "\nServer disconnected.\n";
            break;
        }

        pending.append(buffer, n);

        size_t pos;
        while ((pos = pending.find('\n')) != string::npos) {
            string msg = pending.substr(0, pos);
            pending.erase(0, pos + 1);
            cout << "\n" << msg << "\nYou: " << flush;
        }
    }
}

bool sendAll(SOCKET s, const string& msg) {
    int total = 0;

    while (total < (int)msg.size()) {
        int n = send(s, msg.c_str() + total,
                     (int)msg.size() - total, 0);
        if (n <= 0) return false;
        total += n;
    }

    return true;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP chat server.\n";
    cout << "Type /quit to exit.\n";

    thread receiver(receiveMessages, sock);

    string msg;
    while (running) {
        cout << "You: ";
        if (!getline(cin, msg)) break;

        if (!running) break;

        if (!sendAll(sock, msg + "\n")) break;

        if (msg == "/quit") {
            running = false;
            break;
        }
    }

    running = false;
    shutdown(sock, SD_BOTH);
    receiver.join();

    closesocket(sock);
    WSACleanup();
    return 0;
}
