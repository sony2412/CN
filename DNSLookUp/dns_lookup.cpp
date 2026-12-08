
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Forward DNS lookup: Domain name to IP address
void forwardLookup(string hostname) {

    addrinfo hints{}, *result = nullptr;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    //resolves domain name
    int status = getaddrinfo(
        hostname.c_str(),
        nullptr,
        &hints,
        &result
    );

    if (status != 0) {
        cout << "DNS lookup failed: "
             << gai_strerrorA(status) << endl;
        return;
    }

    cout << "\nIP addresses for " << hostname << ":\n";

    for (addrinfo* p = result; p != nullptr; p = p->ai_next) { //start from first returned address till another address exists p = p->ai_next

        sockaddr_in* addr =
            (sockaddr_in*)p->ai_addr; //converts the socket address pointer to ip address pointer

        char ip[INET_ADDRSTRLEN];

        //Convert binary IP to readable format
        inet_ntop(AF_INET, &addr->sin_addr,
                  ip, sizeof(ip));

        cout << ip << endl;
    }

    freeaddrinfo(result);
}

// Reverse DNS lookup: IP address to hostname
void reverseLookup(string ipAddress) {

    sockaddr_in addr{};
    addr.sin_family = AF_INET;

    //human-readable IP address into binary network format.
    if (inet_pton(AF_INET, ipAddress.c_str(),
                  &addr.sin_addr) != 1) {
        cout << "Invalid IPv4 address!\n";
        return;
    }

    //specifies a sufficiently large buffer size for a hostname
    char hostname[NI_MAXHOST];

    int status = getnameinfo(
        (sockaddr*)&addr,
        sizeof(addr),
        hostname,
        sizeof(hostname),
        nullptr,
        0,
        NI_NAMEREQD
    );

    if (status != 0) {
        cout << "Reverse DNS lookup failed: "
             << gai_strerrorA(status) << endl;
        return;
    }

    cout << "\nHostname for " << ipAddress
         << " is: " << hostname << endl;
}

int main() {

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    int choice;
    string input;

    while (true) {

        cout << "\n===== DNS LOOKUP =====\n";
        cout << "1. Domain name to IP address\n";
        cout << "2. IP address to domain name\n";
        cout << "3. Exit\n";

        cout << "Enter your choice: ";
        cin >> choice;

        if (choice == 3)
            break;

        if (choice == 1) {

            cout << "Enter domain name: ";
            cin >> input;

            forwardLookup(input);

        }
        else if (choice == 2) {

            cout << "Enter IP address: ";
            cin >> input;

            reverseLookup(input);

        }
        else {
            cout << "Invalid choice!\n";
        }
    }

    WSACleanup();

    return 0;
}
