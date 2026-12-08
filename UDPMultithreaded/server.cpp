
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct Client {
    sockaddr_in addr;
    string name; //client name
};

vector<Client> clients;
mutex clientsMutex;

bool sameAddress(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr &&
           a.sin_port == b.sin_port; //checks ip and port address. if it is same
}

void broadcastMessage(SOCKET server, const string& msg,
                      const sockaddr_in& sender) {
    lock_guard<mutex> lock(clientsMutex);

    for (const auto& c : clients) {
        if (!sameAddress(c.addr, sender)) { //if sender and socket doesn't have same address then share the message
            sendto(server, msg.c_str(), (int)msg.size(), 0,
                   (const sockaddr*)&c.addr, sizeof(c.addr));
        }
    }
}

void receiveMessages(SOCKET server) {
    char buffer[1024];

    while (true) {
        sockaddr_in sender{};
        int senderLen = sizeof(sender);

        int n = recvfrom(server, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&sender, &senderLen);

        if (n == SOCKET_ERROR) continue;

        buffer[n] = '\0';
        string msg(buffer);

        if (msg.rfind("JOIN|", 0) == 0) {
            string name = msg.substr(5);
            bool found = false;

            {
                lock_guard<mutex> lock(clientsMutex);

                for (auto& c : clients) {
                    if (sameAddress(c.addr, sender)) {
                        c.name = name;
                        found = true;
                        break;
                    }
                }

                if (!found)
                    clients.push_back({sender, name});
            }

            cout << name << " joined the chat.\n";
            broadcastMessage(server, name + " joined the chat.",
                             sender);
        }
        else if (msg == "/quit") {
            string name = "A client";

            {
                lock_guard<mutex> lock(clientsMutex);

                for (auto it = clients.begin(); it != clients.end(); ++it) {
                    if (sameAddress(it->addr, sender)) {
                        name = it->name;
                        clients.erase(it);
                        break;
                    }
                }
            }

            cout << name << " left the chat.\n";
            broadcastMessage(server, name + " left the chat.", sender);
        }
        else {
            string name = "Client";

            {
                lock_guard<mutex> lock(clientsMutex);

                for (const auto& c : clients) {
                    if (sameAddress(c.addr, sender)) {
                        name = c.name;
                        break;
                    }
                }
            }

            string outgoing = name + ": " + msg;
            cout << outgoing << endl;
            broadcastMessage(server, outgoing, sender);
        }
    }
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    SOCKET server = socket(AF_INET, SOCK_DGRAM, 0);
    if (server == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "UDP server listening on port 5000...\n";

    // Dedicated thread continuously receives UDP datagrams.
    thread receiver(receiveMessages, server);

    // Main thread can send messages to all registered clients.
    string msg;

    while (true) {
        cout << "Server broadcast (or /exit): ";
        if (!getline(cin, msg)) break;

        if (msg == "/exit") break;

        lock_guard<mutex> lock(clientsMutex);

        for (const auto& c : clients) {
            sendto(server, msg.c_str(), (int)msg.size(), 0,
                   (const sockaddr*)&c.addr, sizeof(c.addr));
        }
    }

    // This basic lab server is stopped with /exit.
    closesocket(server);
    receiver.detach();

    WSACleanup();
    return 0;
}
