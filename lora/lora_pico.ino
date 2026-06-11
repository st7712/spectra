#include <RadioLib.h>

#define NSS_PIN   17
#define DIO1_PIN  22
#define NRST_PIN  20
#define BUSY_PIN  21
#define RXEN_PIN  26
#define TXEN_PIN  27

SX1262 radio = new Module(NSS_PIN, DIO1_PIN, NRST_PIN, BUSY_PIN);

void setup() {
  Serial.begin(115200);
  
  while (!Serial); 
  
  Serial.println("Starting up");

  radio.setRfSwitchPins(RXEN_PIN, TXEN_PIN);

  // 868 MHz, 500 kHz bw, SF7
  int state = radio.begin(868.0, 500.0, 6);

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println("Initialization success");
  } else {
    Serial.print("Initialization failed. Error code: ");
    Serial.println(state);
  }
}

void loop() {
  uint8_t buffer[256];
  int state = radio.receive(buffer, 256);

  if (state == RADIOLIB_ERR_NONE) {
    int packetLength = radio.getPacketLength();
    String packet;
    if (buffer[0] == 0xCC) {
      Serial.print("Telemetry|");
      for (int i = 1; i < packetLength; i++) {
        packet += buffer[i]; // ill get back to this later im gonna go sleep now its late  ZZzzzz
      }
      Serial.print(packet);
      Serial.println();
    }
    if (buffer[0] == 0xAA) {
      int chunkId = buffer[1];
      int totalChunks = buffer[2];
      int payloadLength = radio.getPacketLength() - 3;

      Serial.print("Image|");
      Serial.print(chunkId);
      Serial.print("|");
      Serial.print(totalChunks);
      Serial.print("|");

      for (int i = 0; i < payloadLength; i++) {
        if (buffer[i + 3] < 16) Serial.print("0");
        Serial.print(buffer[i + 3], HEX);
      }
      Serial.println();
    }
    Serial.println("RSSI|" + (String)radio.getRSSI());
  }
}