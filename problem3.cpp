//non peer to peer

#include <iostream>
#include <string>
using namespace std;

int main() {

    char ch;

    cout << "Enter a character: ";
    cin >> ch;

    // Convert character into 8-bit ASCII
    int data[8];

    for (int i = 0; i < 8; i++) {
        data[i] = (ch >> (7 - i)) & 1;
    }

    // Hamming (12,8) code
    int code[13] = {0};

    int pos[] = {3, 5, 6, 7, 9, 10, 11, 12};

    // Insert data bits
    for (int i = 0; i < 8; i++) {
        code[pos[i]] = data[i];
    }

    // Calculate even parity bits
    int parityPos[] = {1, 2, 4, 8};

    for (int p : parityPos) {

        int parity = 0;

        for (int i = 1; i <= 12; i++) {
            if ((i & p) != 0 && i != p) {
                parity ^= code[i];
            }
        }

        code[p] = parity;
    }

    // Display transmitted code
    cout << "\nOriginal character: " << ch;

    cout << "\nASCII Code: ";

    for (int i = 0; i < 8; i++)
        cout << data[i];

    cout << "\nHamming Code: ";

    for (int i = 1; i <= 12; i++)
        cout << code[i];

    // Simulate transmission error
    int error;

    cout << "\n\nEnter error position (0 for no error): ";
    cin >> error;

    if (error >= 1 && error <= 12) {
        code[error] = !code[error];
    }
    else if (error != 0) {
        cout << "Invalid error position!";
        return 0;
    }

    // Display received code
    cout << "\nReceived Code: ";

    for (int i = 1; i <= 12; i++)
        cout << code[i];

    // Calculate syndrome
    int syndrome = 0;

    for (int p : parityPos) {

        int parity = 0;

        for (int i = 1; i <= 12; i++) {
            if ((i & p) != 0) {
                parity ^= code[i];
            }
        }

        if (parity == 1)
            syndrome += p;
    }

    // Detect and correct error
    if (syndrome == 0) {
        cout << "\n\nNo error detected!";
    }
    else if (syndrome <= 12) {

        cout << "\n\nError detected at position: "
             << syndrome;

        code[syndrome] = !code[syndrome];

        cout << "\nError corrected successfully!";
    }
    else {
        cout << "\nUncorrectable error!";
        return 0;
    }

    // Display corrected code
    cout << "\nCorrected Code: ";

    for (int i = 1; i <= 12; i++)
        cout << code[i];

    // Extract original data
    char corrected = 0;

    for (int i = 0; i < 8; i++) {
        corrected = (corrected << 1) |
                    code[pos[i]];
    }

    cout << "\nCorrected Character: " << corrected;

    cout << "\n";
    return 0;
}
