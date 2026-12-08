
#include <iostream>
#include <iomanip>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <pcap.h>

using namespace std;

#pragma pack(push, 1)

struct EthernetHeader {
    unsigned char dest[6];
    unsigned char src[6];
    unsigned short type;
};

struct IPHeader {
    unsigned char version_ihl;
    unsigned char tos;
    unsigned short totalLength;
    unsigned short identification;
    unsigned short flags_offset;
    unsigned char ttl;
    unsigned char protocol;
    unsigned short checksum;
    unsigned int srcIP;
    unsigned int destIP;
};

struct TCPHeader {
    unsigned short srcPort;
    unsigned short destPort;
    unsigned int sequence;
    unsigned int acknowledgment;
    unsigned char dataOffset;
    unsigned char flags;
    unsigned short window;
    unsigned short checksum;
    unsigned short urgent;
};

struct UDPHeader {
    unsigned short srcPort;
    unsigned short destPort;
    unsigned short length;
    unsigned short checksum;
};

#pragma pack(pop)

void printMAC(unsigned char mac[]) {
    for (int i = 0; i < 6; i++) {
        cout << hex << setw(2) << setfill('0')
             << (int)mac[i];

        if (i != 5) cout << ":"; //print : after everybyte except last (0-5)
    }
    cout << dec << endl; //switches output back to decimal format
}

void printIP(unsigned int ip) {
    in_addr addr; //stores ip address 
    addr.s_addr = ip;

    cout << inet_ntoa(addr); //converts binary IPv4 into readable string, network to ascii
}

void analyzePacket(const unsigned char* packet,
                   int length) {

    if (length < 14) return; //ethernet header requires at least 14 bytes

    EthernetHeader eth;
    memcpy(&eth, packet, 14);

    unsigned short etherType = ntohs(eth.type);

    cout << "\n========== ETHERNET HEADER ==========\n";

    cout << "Destination MAC: ";
    printMAC(eth.dest);

    cout << "Source MAC: ";
    printMAC(eth.src);

    cout << "EtherType: 0x" << hex
         << etherType << dec << endl; //displays ethernet type in hex

    // Check IPv4
    if (etherType != 0x0800 || length < 34) //ipv4, if not ipv4 or is short then return (ipv4 = 14(ethernet) + 20 (min ipv4 header size))
        return;

    IPHeader ip;
    memcpy(&ip, packet + 14, 20);

    int ipHeaderLength =
        (ip.version_ihl & 0x0F) * 4;

    if ((ip.version_ihl >> 4) != 4 ||
        ipHeaderLength < 20 ||
        length < 14 + ipHeaderLength) //checks if the version is 4 or not
        return;

    cout << "\n========== IP HEADER ==========\n";

    cout << "Version: " << (ip.version_ihl >> 4) << endl;
    cout << "Header Length: "
         << ipHeaderLength << " bytes\n";

    cout << "Total Length: "
         << ntohs(ip.totalLength) << endl;

    cout << "TTL: " << (int)ip.ttl << endl;

    cout << "Protocol: "
         << (int)ip.protocol << endl;

    cout << "Source IP: ";
    printIP(ip.srcIP);
    cout << endl;

    cout << "Destination IP: ";
    printIP(ip.destIP);
    cout << endl;

    const unsigned char* transport =
        packet + 14 + ipHeaderLength;

    int transportLength =
        length - 14 - ipHeaderLength;

    // TCP analysis
    if (ip.protocol == 6 && transportLength >= 20) {

        TCPHeader tcp;
        memcpy(&tcp, transport, 20);

        cout << "\n========== TCP HEADER ==========\n";

        cout << "Source Port: "
             << ntohs(tcp.srcPort) << endl;

        cout << "Destination Port: "
             << ntohs(tcp.destPort) << endl;

        cout << "Sequence Number: "
             << ntohl(tcp.sequence) << endl;

        cout << "Acknowledgment Number: "
             << ntohl(tcp.acknowledgment) << endl;

        cout << "Header Length: "
             << ((tcp.dataOffset >> 4) * 4)
             << " bytes\n";

        cout << "Window Size: "
             << ntohs(tcp.window) << endl;

        cout << "Flags: 0x"
             << hex << (int)tcp.flags << dec << endl;
    }

    // UDP analysis
    else if (ip.protocol == 17 && transportLength >= 8) {

        UDPHeader udp;
        memcpy(&udp, transport, 8);

        cout << "\n========== UDP HEADER ==========\n";

        cout << "Source Port: "
             << ntohs(udp.srcPort) << endl;

        cout << "Destination Port: "
             << ntohs(udp.destPort) << endl;

        cout << "Length: "
             << ntohs(udp.length) << endl;

        cout << "Checksum: 0x"
             << hex << ntohs(udp.checksum)
             << dec << endl;
    }

    cout << "\n====================================\n";
}

int main() {

    char errorBuffer[PCAP_ERRBUF_SIZE];

    pcap_if_t* devices = nullptr;

    if (pcap_findalldevs(&devices, errorBuffer) == -1) {
        cout << "Unable to find network interfaces\n";
        return 1;
    }

    int index = 0;

    cout << "Available Network Interfaces:\n";

    for (pcap_if_t* d = devices; d != nullptr;
         d = d->next) {

        cout << index++ << ". "
             << (d->description ?
                 d->description : d->name) //prints description if exists otherwise name 
             << endl;
    }

    if (index == 0) {
        cout << "No interfaces found\n";
        pcap_freealldevs(devices);
        return 1;
    }

    int choice;

    cout << "\nSelect interface number: ";
    cin >> choice;

    if (choice < 0 || choice >= index) {
        cout << "Invalid selection\n";
        pcap_freealldevs(devices); //release the memory allocated
        return 1;
    }

    pcap_if_t* selected = devices;

    for (int i = 0; i < choice; i++)
        selected = selected->next; //starts from 0 goes on till it doen't reach the selected choice 

    pcap_t* handle = pcap_open_live( 
        selected->name,
        65536, //maximum bytes to capture per packet
        1,
        1000, //timeout in ms
        errorBuffer
    ); //opens the selected network interface for live capturing, returns pointer

    if (!handle) {
        cout << "Capture failed: "
             << errorBuffer << endl;

        pcap_freealldevs(devices);
        return 1;
    }

    cout << "\nPacket Analyzer Started...\n";
    cout << "Press Ctrl+C to stop capture.\n";

    pcap_freealldevs(devices);

    struct pcap_pkthdr* header;
    const unsigned char* packet;

    while (true) {

        int result = pcap_next_ex(
            handle, &header, &packet
        ); //captures next available packet 

        if (result == 1) {
            cout << "\nPacket Size: "
                 << header->caplen << " bytes\n";

            analyzePacket(packet, header->caplen);
        }
        else if (result == -1) {
            cout << "Capture error: "
                 << pcap_geterr(handle) << endl;
            break;
        }
    }

    pcap_close(handle);

    return 0;
}
