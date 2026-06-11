#include <iostream>
#include <unistd.h>
#include <RadioLib.h>
#include <hal/RPi/PiHal.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <csignal>

using namespace std;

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

    int state = radio.begin(868.0, 500.0, 7);

    if(state == RADIOLIB_ERR_NONE) {
        cout << "Initialization successful" << endl;
    } else {
        cout << "Initialization failed, code: " << state << endl;
        return state;
    }

    srand (time(0));

    int packetCounter = 0;

    while (!stopFlag) {
        packetCounter++;

        string payload = "Alt: " + to_string(packetCounter * 10) + "m | Temp : " + to_string(rand() % 14 + 20) + "C" + " | Hum: " + to_string(50 + packetCounter) + "%" + "Alt: 1840m | Temp : 24C | Hum: 234%fhdskjfhsdjkfhdskjfhdskjfhsdjkfhdsjkfjkfldsjlkfjsdlkfjsdlkjfhsdjdskjfhdskjfhsdjkfhdsjkfjkfldsjlkfjsdlkfjsdlkfhdskjfhsdjkddddddddddfhdskjfhdskjjjjjjjjjjjfhsdjkfhdsjkf";
        
        cout << "Transmitting packet: " << payload << endl;

        state = radio.transmit(payload.c_str());

        if (state == RADIOLIB_ERR_NONE) {
            cout << "Sent" << endl;
        } else {
            cout << "Failed, code: " << state << endl;
        }

        sleep(0.3); // sleep for 330 ms before sending the next packet
    }

    cout << "Exiting" << endl;

    delete hal;

    return 0;
}