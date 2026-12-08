
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
using namespace std;

// Convert voltage level into graph row
int getRow(int level) {
    if (level == 1) return 0;
    if (level == 0) return 2;
    return 4;
}

// Function to draw waveform
void drawGraph(string title, vector<int> signal,
               string data) {

    int width = signal.size() * 4;

    vector<string> graph(5, string(width + 1, ' '));  //creates empty graph, 5 is the row from 0 to 4     

    // Draw horizontal signal lines
    for (int i = 0; i < signal.size(); i++) { //goes through every voltage level

        int row = getRow(signal[i]); //finds the corresponding graph row 

        for (int x = i * 4; x <= (i + 1) * 4; x++) { //draws - character horizontally
            graph[row][x] = '-';
        }
    }

    // Draw vertical transitions
    for (int i = 1; i < signal.size(); i++) {

        if (signal[i] != signal[i - 1]) {

            int oldRow = getRow(signal[i - 1]);
            int newRow = getRow(signal[i]);
            int x = i * 4;

            int start = min(oldRow, newRow);
            int end = max(oldRow, newRow);

            for (int y = start; y <= end; y++) {
                graph[y][x] = '|';
            }

            graph[oldRow][x] = '+';
            graph[newRow][x] = '+';
        }
    }

    cout << "\n";
    cout << "  " << title << "\n";
    cout << "  " << string(title.length(), '=') << "\n\n";

    // Display waveform
    cout << " +1 | " << graph[0] << "\n";
    cout << "    | " << graph[1] << "\n";
    cout << "  0 | " << graph[2] << "\n";
    cout << "    | " << graph[3] << "\n";
    cout << " -1 | " << graph[4] << "\n";

    // Display bit values
    cout << "    +";
    for (int i = 0; i <= width; i++) {
        if (i % 8 == 0)
            cout << "|";
        else
            cout << "-";
    }
    cout << "\n";

    cout << "     ";
    for (int i = 0; i < data.length(); i++) {
        cout << string(3, ' ') << data[i];
        cout << "    ";
    }

    cout << "\n";
}

// Add two half-bit levels for NRZ signals
vector<int> makeNRZ(vector<int> levels) {
    vector<int> result;

    for (int level : levels) {
        result.push_back(level);
        result.push_back(level);
    }

    return result;
}

int main() {

    string data;

    cout << "       DIGITAL LINE ENCODING\n";

    cout << "\nEnter binary data: ";
    cin >> data;

    // Validate input
    for (char bit : data) {
        if (bit != '0' && bit != '1') {
            cout << "\nInvalid binary input!\n";
            return 0;
        }
    }

    vector<int> uni, polar, nrzi, ami;
    vector<int> manchester, diffManchester;

    int nrziLevel = -1;
    int amiLevel = -1;
    int diffLevel = 1;

    for (char bit : data) {

        // 1. Unipolar NRZ
        uni.push_back(bit == '1' ? 1 : 0); //if bit = 1 push 1 else 0 

        // 2. Polar NRZ-L
        polar.push_back(bit == '1' ? 1 : -1); //if bit = 1 push 1 else -1 

        // 3. NRZ-I
        if (bit == '1')
            nrziLevel = -nrziLevel; //inverts the value of nrzi on encountering 1 

        nrzi.push_back(nrziLevel); //pushes it in the vector

        // 4. Bipolar AMI
        if (bit == '1') {
            amiLevel = -amiLevel;
            ami.push_back(amiLevel); //on 1, inverts the value
        }
        else {
            ami.push_back(0); //if 0 then pushes 0 in the vector
        }

        // 5. Manchester Encoding
        if (bit == '1') {
            manchester.push_back(-1); //from low to high 
            manchester.push_back(1);
        }
        else {
            manchester.push_back(1); //from high to low
            manchester.push_back(-1);
        }

        // 6. Differential Manchester
        if (bit == '0')
            diffLevel = -diffLevel; //transition on 0

        diffManchester.push_back(diffLevel);

        diffLevel = -diffLevel;

        diffManchester.push_back(diffLevel);
    }

    // Display input
    cout << "             INPUT DATA\n";

    cout << "\nBinary Data : " << data << "\n";
    cout << "Number of Bits : " << data.length() << "\n";

    // Draw all six waveforms
    drawGraph("1. UNIPOLAR NRZ",
              makeNRZ(uni), data);

    drawGraph("2. POLAR NRZ-L",
              makeNRZ(polar), data);

    drawGraph("3. NRZ INVERTED (NRZ-I)",
              makeNRZ(nrzi), data);

    drawGraph("4. BIPOLAR AMI",
              makeNRZ(ami), data);

    drawGraph("5. MANCHESTER ENCODING",
              manchester, data);

    drawGraph("6. DIFFERENTIAL MANCHESTER",
              diffManchester, data);


    return 0;
}
