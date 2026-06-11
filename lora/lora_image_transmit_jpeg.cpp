#include <iostream>
#include <unistd.h>
#include <RadioLib.h>
#include <hal/RPi/PiHal.h>
#include <csignal>
#include <fstream>
#include <vector>
#include <chrono>

using namespace std;
using namespace std::chrono;

volatile sig_atomic_t stopFlag = 0;

void handleSigInt(int signum) {
    cout << "Interrupt signal (" << signum << ") received. Stopping..." << endl;
    stopFlag = 1;
}

PiHal* hal = new PiHal(0);

// NSS: NOT CONNECTED - bc of linux (normally 8), DIO1: 24, NRST: 22, BUSY: 23
SX1262 radio = new Module(hal, RADIOLIB_NC, 24, 22, 23);

int main() {
    signal(SIGINT, handleSigInt);

    cout << "Starting up" << endl;

    // RXEN: 5, TXEN: 6
    radio.setRfSwitchPins(5, 6);

    // 868 mhz, 500 khz bandwidth, SF7
    int state = radio.begin(868.0, 500.0, 6);

    if(state == RADIOLIB_ERR_NONE) {
        cout << "Initialization successful" << endl;
    } else {
        cout << "Initialization failed, code: " << state << endl;
        return state;
    }

    ifstream file("./test.jpg", ios::binary);

    if (!file) {
        cerr << "Error opening file" << endl;
        return 1;
    }

    vector<uint8_t> imgData(istreambuf_iterator<char>(file), {});
    file.close();

    cout << "File size: " << imgData.size() << " bytes" << endl;

    int maxPayloadSize = 240;
    int totalPackets = (imgData.size() + maxPayloadSize - 1) / maxPayloadSize;

    cout << "Total packets to send: " << totalPackets << endl;

    auto startTime = high_resolution_clock::now();

    for (int i = 0; i < totalPackets && !stopFlag; i++) {
        vector<uint8_t> packet;

        packet.push_back(0xAA); // starting byte which clarifies it's an image
        packet.push_back(i); // packet number
        packet.push_back(totalPackets); // total packets

        int offset = i * maxPayloadSize;
        int length = min(maxPayloadSize, (int)imgData.size() - offset);
        packet.insert(packet.end(), imgData.begin() + offset, imgData.begin() + offset + length);

        state = radio.transmit(packet.data(), packet.size());

        if (state == RADIOLIB_ERR_NONE) {
            cout << "Packet " << i + 1 << "/" << totalPackets << " transmitted successfully" << endl;
        } else {
            cout << "Packet " << i + 1 << "/" << totalPackets << " transmission failed, code: " << state << endl;
        }

        usleep(10000); // small delay between packets to avoid overwhelming the receiver
    }

    auto endTime = high_resolution_clock::now();

    auto duration = duration_cast<milliseconds>(endTime - startTime);

    cout << "Transmission completed in " << (duration.count() / 1000.0) << " seconds" << endl;

    cout << "All packets transmitted" << endl;

    delete hal;

    return 0;
}