#include <iostream>
#include <unistd.h>
#include <RadioLib.h>
#include <hal/RPi/PiHal.h>
#include <csignal>
#include <vector>
#include <chrono>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;
using namespace std::chrono;

volatile sig_atomic_t stopFlag = 0;

void handleSigInt(int signum) {
    cout << "Stopping..." << endl;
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
    int state = radio.begin(868.0, 500.0, 7);

    if(state == RADIOLIB_ERR_NONE) {
        cout << "Initialization successful" << endl;
    } else {
        cout << "Initialization failed, code: " << state << endl;
        return state;
    }

    int width, height, channels;

    // load the image as grayscale (1 channel) to simplify transmission
    unsigned char *img = stbi_load("../test.jpg", &width, &height, &channels, 1);

    if (img == NULL) {
        cerr << "Failed to load image: " << stbi_failure_reason() << endl;
        return 1;
    }

    int totalPixels = width * height;
    cout << "Image loaded: " << width << "x" << height << ", total pixels: " << totalPixels << endl;

    int maxPayloadSize = 240;
    int totalPackets = (totalPixels + maxPayloadSize - 1) / maxPayloadSize;

    cout << "Total packets to send: " << totalPackets << endl;

    auto startTime = high_resolution_clock::now();

    for (int i = 0; i < totalPackets && !stopFlag; i++) {
        vector<uint8_t> packet;

        packet.push_back(0xBB); // starting byte which clarifies it's an image
        packet.push_back(i); // packet number
        packet.push_back(totalPackets); // total packets

        int offset = i * maxPayloadSize;
        int length = min(maxPayloadSize, totalPixels - offset);

        packet.insert(packet.end(), img + offset, img + offset + length);

        state = radio.transmit(packet.data(), packet.size());

        if (state == RADIOLIB_ERR_NONE) {
            cout << "Packet " << i + 1 << "/" << totalPackets << " transmitted successfully" << endl;
        } else {
            cout << "Packet " << i + 1 << "/" << totalPackets << " transmission failed, code: " << state << endl;
        }

        usleep(100000); // small delay between packets to avoid overwhelming the receiver
    }

    auto endTime = high_resolution_clock::now();

    auto duration = duration_cast<milliseconds>(endTime - startTime);

    cout << "Transmission completed in " << (duration.count() / 1000.0) << " seconds" << endl;

    cout << "All packets transmitted" << endl;

    stbi_image_free(img);

    delete hal;

    return 0;
}