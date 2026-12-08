
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

vector<SOCKET> clients; //creates a vector which stores socket descriptors or all connected clients
mutex clientsMutex;

bool sendAll(SOCKET s, const string& msg) {
    int sentTotal = 0;
    while (sentTotal < (int)msg.size()) {
        int n = send(s, msg.c_str() + sentTotal,
                     (int)msg.size() - sentTotal, 0);
        if (n <= 0) return false;
        sentTotal += n;
    }
    return true;
}

void broadcast(const string& msg, SOCKET sender) { //sends message from one client to other
    lock_guard<mutex> lock(clientsMutex); //locks mutex

    for (SOCKET c : clients) {
        if (c != sender)
            sendAll(c, msg);
    }
}

void handleClient(SOCKET client) {
    char buffer[1024];
    string pending; //stores received data until a complete message is available 

    while (true) {
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) break;

        pending.append(buffer, n); //appends the data received till n 

        size_t pos;
        while ((pos = pending.find('\n')) != string::npos) { //stores the postion of /n in pos and string::npos indicates that the character was not found
            //this condition means to keep processing while a complete newline-terminated message
            string msg = pending.substr(0, pos);
            pending.erase(0, pos + 1); //removes the message after copying it in msg

            if (msg == "/quit") {
                goto cleanup;
            }

            cout << "Received: " << msg << endl;
            broadcast(msg + "\n", client);
        }
    }

cleanup:
    {
        lock_guard<mutex> lock(clientsMutex);
        clients.erase(remove(clients.begin(), clients.end(), client), clients.end());
        //removes the unwanted elements from the vector
    }

    shutdown(client, SD_BOTH); //disable sending and receiving from both sides(SD_BOTH) 
    closesocket(client);
    cout << "A client disconnected.\n";
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(server, SOMAXCONN) == SOCKET_ERROR) {
        cout << "Server setup failed.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "TCP server listening on port 5000...\n";

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        {
            lock_guard<mutex> lock(clientsMutex);
            clients.push_back(client);
        }

        cout << "New client connected. Total clients: "
             << clients.size() << endl;

        thread(handleClient, client).detach();
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
