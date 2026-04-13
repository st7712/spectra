#include <iostream>
#include <unistd.h>
#include <RadioLib.h>
#include <hal/RPi/PiHal.h>
#include <csignal>
#include <vector>
#include <chrono>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

using namespace std;
using namespace std::chrono;

volatile sig_atomic_t stopFlag = 0;

void handleSigInt(int signum) { stopFlag = 1; }

void write_to_vector(void *context, void *data, int size) {
    vector<uint8_t> *buffer = (vector<uint8_t> *)context;
    uint8_t *byteData = (uint8_t *)data;
    buffer->insert(buffer->end(), byteData, byteData + size);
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

    if (state != RADIOLIB_ERR_NONE) { return 1; }


    int width, height, channels;
    // load the image as grayscale (1 channel) to simplify transmission
    unsigned char *img = stbi_load("../test.jpg", &width, &height, &channels, 1);

    if (img == NULL) {
        cerr << "Failed to load image: " << stbi_failure_reason() << endl;
        return 1;
    }

    vector<uint8_t> compressedJpeg;
    int jpegQuality = 10;

    stbi_write_jpg_to_func(write_to_vector, &compressedJpeg, width, height, 1, img, jpegQuality);
    stbi_image_free(img);

    cout << "Original size: " << width * height << " bytes" << endl;
    cout << "Compressed JPEG size: " << compressedJpeg.size() << " bytes" << endl;

    int maxPayloadSize = 240;
    int totalPackets = (compressedJpeg.size() + maxPayloadSize - 1) / maxPayloadSize;

    cout << "Total packets to send: " << totalPackets << endl;

    int currentPacket = 0;
    int altitude = 0;

    auto startTime = steady_clock::now();

    auto lastTelemetryTime = steady_clock::now();

    while (!stopFlag) {
        auto now = steady_clock::now();
        long elapsed = duration_cast<milliseconds>(now - lastTelemetryTime).count();

        vector<uint8_t> packet;

        if (elapsed >= 2000) {
            altitude += 15;
            string telemetry = to_string(altitude) + ";" + "3.7"; // made up telemetry data lol

            packet.push_back(0xCC); // starting byte which clarifies that it's telemetry
            packet.insert(packet.end(), telemetry.begin(), telemetry.end());
            cout << "Telemetry sent" << endl;
            lastTelemetryTime = now;
        }
        else {
            if (currentPacket == 0) {
                startTime = now;
            }
            packet.push_back(0xAA); 
            packet.push_back(currentPacket);
            packet.push_back(totalPackets);

            int offset = currentPacket * maxPayloadSize;
            int length = min(maxPayloadSize, (int)compressedJpeg.size() - offset);
            packet.insert(packet.end(), compressedJpeg.begin() + offset, compressedJpeg.begin() + offset + length);

            cout << "Packet " << currentPacket + 1 << "/" << totalPackets << endl;

            currentPacket++;

            if (currentPacket >= totalPackets) { 
                auto endTime = steady_clock::now();
                auto duration = duration_cast<milliseconds>(endTime - startTime);
                cout << "Transmission completed in " << (duration.count() / 1000.0) << " seconds" << endl;
                currentPacket = 0;
            }
        }

        radio.transmit(packet.data(), packet.size());

        usleep(50000);
    }

    delete hal;

    return 0;
}