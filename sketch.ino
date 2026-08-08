#include <DHT.h>
#include <mbedtls/aes.h>
#include <mbedtls/md.h>

// ============================================================
// SECURE EMBEDDED IoT SENSOR NODE
//
// Features:
// 1. DHT22 sensing
// 2. Structured sensor packet
// 3. AES-128 encryption
// 4. HMAC-SHA256 authentication
// 5. Packet integrity verification
// 6. Replay attack detection
// 7. Tamper detection
// 8. Wrong-key detection
// 9. Unauthorized-device detection
// 10. Security event logging
//
// This is an educational embedded-security prototype.
// ============================================================


// ============================================================
// DHT22
// ============================================================

#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);


// ============================================================
// AES-128 ENCRYPTION KEY
// 16 bytes = 128 bits
// ============================================================

const unsigned char AES_KEY[16] = {
  0x12, 0x34, 0x56, 0x78,
  0x9A, 0xBC, 0xDE, 0xF0,
  0x12, 0x34, 0x56, 0x78,
  0x9A, 0xBC, 0xDE, 0xF0
};


// ============================================================
// HMAC AUTHENTICATION KEY
// Separate from AES key
// ============================================================

const unsigned char AUTH_KEY[16] = {
  0xA1, 0xB2, 0xC3, 0xD4,
  0xE5, 0xF6, 0x17, 0x28,
  0x39, 0x4A, 0x5B, 0x6C,
  0x7D, 0x8E, 0x9F, 0x10
};


// ============================================================
// PACKET FORMAT
//
// Total = 16 bytes
//
// Device ID      = 4 bytes
// Counter        = 4 bytes
// Temperature    = 2 bytes
// Humidity       = 2 bytes
// Message Type   = 1 byte
// Reserved       = 3 bytes
// ============================================================

struct SensorPacket {

  char deviceID[4];

  uint32_t counter;

  int16_t temperature;

  int16_t humidity;

  uint8_t messageType;

  uint8_t reserved[3];
};


// ============================================================
// SECURITY PARAMETERS
// ============================================================

#define AES_BLOCK_SIZE 16
#define TAG_SIZE 8
#define SECURE_FRAME_SIZE 28


// ============================================================
// PACKET COUNTERS
// ============================================================

uint32_t packetCounter = 0;

uint32_t lastAcceptedCounter = 0;

bool firstPacketReceived = false;


// ============================================================
// SECURITY STATISTICS
// ============================================================

uint32_t validPackets = 0;

uint32_t replayAttacks = 0;

uint32_t tamperAttacks = 0;

uint32_t authenticationFailures = 0;

uint32_t unauthorizedDevices = 0;


// ============================================================
// STORE A VALID OLD PACKET
// Used later to demonstrate replay attack
// ============================================================

unsigned char storedReplayFrame[SECURE_FRAME_SIZE];

bool replayFrameAvailable = false;


// ============================================================
// PRINT HEX DATA
// ============================================================

void printHex(
  const unsigned char *data,
  int length
) {

  for (int i = 0; i < length; i++) {

    if (data[i] < 0x10) {
      Serial.print("0");
    }

    Serial.print(data[i], HEX);
    Serial.print(" ");
  }

  Serial.println();
}


// ============================================================
// CREATE HMAC-SHA256
// ============================================================

void generateHMAC(
  const unsigned char *data,
  size_t dataLength,
  unsigned char *output
) {

  const mbedtls_md_info_t *mdInfo =
    mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);


  mbedtls_md_hmac(
    mdInfo,
    AUTH_KEY,
    sizeof(AUTH_KEY),
    data,
    dataLength,
    output
  );
}


// ============================================================
// CREATE AUTHENTICATION TAG
//
// HMAC covers:
//   Counter
//   Ciphertext
//
// Therefore modifying either causes authentication failure.
// ============================================================

void createAuthenticationTag(
  uint32_t counter,
  const unsigned char *ciphertext,
  unsigned char *tag
) {

  unsigned char authenticationData[20];

  memcpy(
    authenticationData,
    &counter,
    4
  );

  memcpy(
    authenticationData + 4,
    ciphertext,
    16
  );


  unsigned char fullHMAC[32];

  generateHMAC(
    authenticationData,
    sizeof(authenticationData),
    fullHMAC
  );


  memcpy(
    tag,
    fullHMAC,
    TAG_SIZE
  );
}


// ============================================================
// COMPARE AUTHENTICATION TAG
// ============================================================

bool verifyAuthenticationTag(
  uint32_t counter,
  const unsigned char *ciphertext,
  const unsigned char *receivedTag
) {

  unsigned char expectedTag[TAG_SIZE];

  createAuthenticationTag(
    counter,
    ciphertext,
    expectedTag
  );


  bool valid = true;

  for (int i = 0; i < TAG_SIZE; i++) {

    if (expectedTag[i] != receivedTag[i]) {

      valid = false;
    }
  }

  return valid;
}


// ============================================================
// AES ENCRYPTION
// ============================================================

void encryptPacket(
  SensorPacket *packet,
  unsigned char *ciphertext
) {

  mbedtls_aes_context aes;

  mbedtls_aes_init(&aes);


  mbedtls_aes_setkey_enc(
    &aes,
    AES_KEY,
    128
  );


  mbedtls_aes_crypt_ecb(
    &aes,
    MBEDTLS_AES_ENCRYPT,
    (unsigned char *)packet,
    ciphertext
  );


  mbedtls_aes_free(&aes);
}


// ============================================================
// AES DECRYPTION
// ============================================================

void decryptPacket(
  const unsigned char *ciphertext,
  SensorPacket *packet
) {

  mbedtls_aes_context aes;

  mbedtls_aes_init(&aes);


  mbedtls_aes_setkey_dec(
    &aes,
    AES_KEY,
    128
  );


  mbedtls_aes_crypt_ecb(
    &aes,
    MBEDTLS_AES_DECRYPT,
    ciphertext,
    (unsigned char *)packet
  );


  mbedtls_aes_free(&aes);
}


// ============================================================
// PRINT SENSOR PACKET
// ============================================================

void printPacket(
  SensorPacket *packet
) {

  Serial.print("Device ID: ");

  for (int i = 0; i < 4; i++) {
    Serial.print(packet->deviceID[i]);
  }

  Serial.println();


  Serial.print("Counter: ");

  Serial.println(
    packet->counter
  );


  Serial.print("Temperature: ");

  Serial.print(
    packet->temperature / 10.0
  );

  Serial.println(" C");


  Serial.print("Humidity: ");

  Serial.print(
    packet->humidity / 10.0
  );

  Serial.println(" %");


  Serial.print("Message Type: ");

  Serial.println(
    packet->messageType
  );
}


// ============================================================
// BUILD SECURE FRAME
//
// Frame:
//
// [Counter: 4 bytes]
// [Ciphertext: 16 bytes]
// [HMAC Tag: 8 bytes]
//
// Total = 28 bytes
// ============================================================

void buildSecureFrame(
  SensorPacket *packet,
  unsigned char *frame
) {

  unsigned char ciphertext[16];

  unsigned char tag[8];


  // AES encryption

  encryptPacket(
    packet,
    ciphertext
  );


  // Authentication

  createAuthenticationTag(
    packet->counter,
    ciphertext,
    tag
  );


  // Counter

  memcpy(
    frame,
    &packet->counter,
    4
  );


  // Ciphertext

  memcpy(
    frame + 4,
    ciphertext,
    16
  );


  // Authentication tag

  memcpy(
    frame + 20,
    tag,
    8
  );
}


// ============================================================
// RECEIVER
//
// This function performs:
//
// 1. Authentication
// 2. Decryption
// 3. Device verification
// 4. Replay detection
// ============================================================

bool processReceivedFrame(
  unsigned char *frame
) {

  uint32_t receivedCounter;


  unsigned char ciphertext[16];

  unsigned char receivedTag[8];


  // ----------------------------------------------------------
  // Extract counter
  // ----------------------------------------------------------

  memcpy(
    &receivedCounter,
    frame,
    4
  );


  // ----------------------------------------------------------
  // Extract ciphertext
  // ----------------------------------------------------------

  memcpy(
    ciphertext,
    frame + 4,
    16
  );


  // ----------------------------------------------------------
  // Extract authentication tag
  // ----------------------------------------------------------

  memcpy(
    receivedTag,
    frame + 20,
    8
  );


  Serial.println();
  Serial.println(
    "---------- RECEIVER ----------"
  );


  Serial.print(
    "Received Counter: "
  );

  Serial.println(
    receivedCounter
  );


  // ----------------------------------------------------------
  // AUTHENTICATION CHECK
  // ----------------------------------------------------------

  bool authenticated =
    verifyAuthenticationTag(
      receivedCounter,
      ciphertext,
      receivedTag
    );


  if (!authenticated) {

    authenticationFailures++;

    Serial.println();
    Serial.println(
      "AUTHENTICATION FAILED"
    );

    Serial.println(
      "PACKET REJECTED"
    );

    return false;
  }


  Serial.println(
    "AUTHENTICATION: PASS"
  );


  // ----------------------------------------------------------
  // DECRYPT
  // ----------------------------------------------------------

  SensorPacket packet;


  decryptPacket(
    ciphertext,
    &packet
  );


  // ----------------------------------------------------------
  // DEVICE AUTHENTICATION
  // ----------------------------------------------------------

  bool validDevice = true;


  if (packet.deviceID[0] != 'E' ||
      packet.deviceID[1] != 'S' ||
      packet.deviceID[2] != 'P' ||
      packet.deviceID[3] != '1') {

    validDevice = false;
  }


  if (!validDevice) {

    unauthorizedDevices++;

    Serial.println(
      "UNAUTHORIZED DEVICE"
    );

    Serial.println(
      "PACKET REJECTED"
    );

    return false;
  }


  Serial.println(
    "DEVICE ID: AUTHORIZED"
  );


  // ----------------------------------------------------------
  // REPLAY PROTECTION
  // ----------------------------------------------------------

  if (
    firstPacketReceived &&
    receivedCounter <= lastAcceptedCounter
  ) {

    replayAttacks++;

    Serial.println();
    Serial.println(
      "!!! REPLAY ATTACK DETECTED !!!"
    );

    Serial.print(
      "Received Counter: "
    );

    Serial.println(
      receivedCounter
    );


    Serial.print(
      "Latest Accepted: "
    );

    Serial.println(
      lastAcceptedCounter
    );


    Serial.println(
      "PACKET REJECTED"
    );

    return false;
  }


  // ----------------------------------------------------------
  // UPDATE SECURITY STATE
  // ----------------------------------------------------------

  lastAcceptedCounter =
    receivedCounter;

  firstPacketReceived = true;

  validPackets++;


  // ----------------------------------------------------------
  // DISPLAY VALID PACKET
  // ----------------------------------------------------------

  Serial.println();

  Serial.println(
    "---------- DECRYPTED DATA ----------"
  );

  printPacket(
    &packet
  );


  Serial.println();

  Serial.println(
    "PACKET ACCEPTED"
  );


  return true;
}


// ============================================================
// NORMAL SENSOR TRANSMISSION
// ============================================================

void sendNormalPacket() {

  float humidity =
    dht.readHumidity();

  float temperature =
    dht.readTemperature();


  if (
    isnan(humidity) ||
    isnan(temperature)
  ) {

    Serial.println(
      "DHT22 reading failed!"
    );

    return;
  }


  // ----------------------------------------------------------
  // Create packet
  // ----------------------------------------------------------

  SensorPacket packet;


  packet.deviceID[0] = 'E';
  packet.deviceID[1] = 'S';
  packet.deviceID[2] = 'P';
  packet.deviceID[3] = '1';


  packet.counter =
    packetCounter++;


  packet.temperature =
    (int16_t)(temperature * 10);


  packet.humidity =
    (int16_t)(humidity * 10);


  packet.messageType = 1;


  for (int i = 0; i < 3; i++) {

    packet.reserved[i] = 0;
  }


  Serial.println();
  Serial.println();
  Serial.println(
    "======================================"
  );

  Serial.println(
    "       NORMAL SENSOR TRANSMISSION"
  );

  Serial.println(
    "======================================"
  );


  Serial.println();

  Serial.println(
    "ORIGINAL SENSOR DATA"
  );

  printPacket(
    &packet
  );


  // ----------------------------------------------------------
  // Build secure frame
  // ----------------------------------------------------------

  unsigned char secureFrame[28];


  buildSecureFrame(
    &packet,
    secureFrame
  );


  // ----------------------------------------------------------
  // Display ciphertext
  // ----------------------------------------------------------

  Serial.println();

  Serial.println(
    "AES CIPHERTEXT:"
  );

  printHex(
    secureFrame + 4,
    16
  );


  Serial.println(
    "HMAC TAG:"
  );

  printHex(
    secureFrame + 20,
    8
  );


  // ----------------------------------------------------------
  // Store first valid frame for replay test
  // ----------------------------------------------------------

  if (!replayFrameAvailable) {

    memcpy(
      storedReplayFrame,
      secureFrame,
      28
    );

    replayFrameAvailable = true;
  }


  // ----------------------------------------------------------
  // Receiver
  // ----------------------------------------------------------

  processReceivedFrame(
    secureFrame
  );
}


// ============================================================
// REPLAY ATTACK
// ============================================================

void replayAttack() {

  if (!replayFrameAvailable) {

    return;
  }


  Serial.println();
  Serial.println();
  Serial.println(
    "######################################"
  );

  Serial.println(
    "          REPLAY ATTACK"
  );

  Serial.println(
    "######################################"
  );


  Serial.println();

  Serial.println(
    "Attacker retransmits an old valid packet..."
  );


  processReceivedFrame(
    storedReplayFrame
  );
}


// ============================================================
// TAMPER ATTACK
// ============================================================

void tamperAttack() {

  float humidity =
    dht.readHumidity();

  float temperature =
    dht.readTemperature();


  SensorPacket packet;


  packet.deviceID[0] = 'E';
  packet.deviceID[1] = 'S';
  packet.deviceID[2] = 'P';
  packet.deviceID[3] = '1';


  packet.counter =
    packetCounter++;


  packet.temperature =
    (int16_t)(temperature * 10);


  packet.humidity =
    (int16_t)(humidity * 10);


  packet.messageType = 1;


  for (int i = 0; i < 3; i++) {

    packet.reserved[i] = 0;
  }


  unsigned char frame[28];


  buildSecureFrame(
    &packet,
    frame
  );


  Serial.println();
  Serial.println();
  Serial.println(
    "######################################"
  );

  Serial.println(
    "           TAMPER ATTACK"
  );

  Serial.println(
    "######################################"
  );


  Serial.println(
    "Original encrypted packet created."
  );


  // ----------------------------------------------------------
  // Attacker modifies ciphertext
  // ----------------------------------------------------------

  frame[4] ^= 0xFF;


  Serial.println(
    "Attacker modified ciphertext!"
  );


  processReceivedFrame(
    frame
  );
}


// ============================================================
// WRONG KEY ATTACK
// ============================================================

void wrongKeyAttack() {

  float humidity =
    dht.readHumidity();

  float temperature =
    dht.readTemperature();


  SensorPacket packet;


  packet.deviceID[0] = 'E';
  packet.deviceID[1] = 'S';
  packet.deviceID[2] = 'P';
  packet.deviceID[3] = '1';


  packet.counter =
    packetCounter++;


  packet.temperature =
    (int16_t)(temperature * 10);


  packet.humidity =
    (int16_t)(humidity * 10);


  packet.messageType = 1;


  for (int i = 0; i < 3; i++) {

    packet.reserved[i] = 0;
  }


  unsigned char ciphertext[16];

  unsigned char fakeTag[8];


  // ----------------------------------------------------------
  // Encrypt correctly
  // ----------------------------------------------------------

  encryptPacket(
    &packet,
    ciphertext
  );


  // ----------------------------------------------------------
  // Generate fake authentication tag
  // using WRONG key
  // ----------------------------------------------------------

  const unsigned char WRONG_KEY[16] = {
    0xFF, 0xEE, 0xDD, 0xCC,
    0xBB, 0xAA, 0x99, 0x88,
    0x77, 0x66, 0x55, 0x44,
    0x33, 0x22, 0x11, 0x00
  };


  unsigned char authData[20];

  memcpy(
    authData,
    &packet.counter,
    4
  );


  memcpy(
    authData + 4,
    ciphertext,
    16
  );


  const mbedtls_md_info_t *mdInfo =
    mbedtls_md_info_from_type(
      MBEDTLS_MD_SHA256
    );


  unsigned char fullHMAC[32];


  mbedtls_md_hmac(
    mdInfo,
    WRONG_KEY,
    sizeof(WRONG_KEY),
    authData,
    sizeof(authData),
    fullHMAC
  );


  memcpy(
    fakeTag,
    fullHMAC,
    8
  );


  unsigned char frame[28];


  memcpy(
    frame,
    &packet.counter,
    4
  );


  memcpy(
    frame + 4,
    ciphertext,
    16
  );


  memcpy(
    frame + 20,
    fakeTag,
    8
  );


  Serial.println();
  Serial.println();
  Serial.println(
    "######################################"
  );

  Serial.println(
    "           WRONG KEY ATTACK"
  );

  Serial.println(
    "######################################"
  );


  Serial.println(
    "Attacker used an incorrect secret key."
  );


  processReceivedFrame(
    frame
  );
}


// ============================================================
// UNAUTHORIZED DEVICE ATTACK
// ============================================================

void unauthorizedDeviceAttack() {

  SensorPacket packet;


  // Fake device ID

  packet.deviceID[0] = 'E';
  packet.deviceID[1] = 'X';
  packet.deviceID[2] = 'T';
  packet.deviceID[3] = '1';


  packet.counter =
    packetCounter++;


  packet.temperature = 300;

  packet.humidity = 600;

  packet.messageType = 1;


  for (int i = 0; i < 3; i++) {

    packet.reserved[i] = 0;
  }


  unsigned char frame[28];


  buildSecureFrame(
    &packet,
    frame
  );


  Serial.println();
  Serial.println();
  Serial.println(
    "######################################"
  );

  Serial.println(
    "       UNAUTHORIZED DEVICE"
  );

  Serial.println(
    "######################################"
  );


  Serial.println(
    "Unknown device attempted transmission."
  );


  processReceivedFrame(
    frame
  );
}


// ============================================================
// SECURITY REPORT
// ============================================================

void securityReport() {

  Serial.println();
  Serial.println();
  Serial.println(
    "======================================"
  );

  Serial.println(
    "         SECURITY REPORT"
  );

  Serial.println(
    "======================================"
  );


  Serial.print(
    "Valid Packets       : "
  );

  Serial.println(
    validPackets
  );


  Serial.print(
    "Replay Attacks      : "
  );

  Serial.println(
    replayAttacks
  );


  Serial.print(
    "Tamper Attempts     : "
  );

  Serial.println(
    tamperAttacks
  );


  Serial.print(
    "Auth Failures       : "
  );

  Serial.println(
    authenticationFailures
  );


  Serial.print(
    "Unauthorized Devices: "
  );

  Serial.println(
    unauthorizedDevices
  );


  Serial.println(
    "======================================"
  );
}


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  dht.begin();

  delay(2000);


  Serial.println();
  Serial.println();
  Serial.println(
    "======================================"
  );

  Serial.println(
    " SECURE EMBEDDED IoT SECURITY SYSTEM"
  );

  Serial.println(
    "======================================"
  );

  Serial.println(
    "AES-128 Encryption"
  );

  Serial.println(
    "HMAC-SHA256 Authentication"
  );

  Serial.println(
    "Replay Protection"
  );

  Serial.println(
    "Tamper Detection"
  );

  Serial.println(
    "Device Authentication"
  );

  Serial.println(
    "======================================"
  );
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop() {

  // ----------------------------------------------------------
  // 1. NORMAL PACKET
  // ----------------------------------------------------------

  sendNormalPacket();

  delay(2500);


  // ----------------------------------------------------------
  // 2. SECOND NORMAL PACKET
  // ----------------------------------------------------------

  sendNormalPacket();

  delay(2500);


  // ----------------------------------------------------------
  // 3. REPLAY ATTACK
  // ----------------------------------------------------------

  replayAttack();

  delay(2500);


  // ----------------------------------------------------------
  // 4. TAMPER ATTACK
  // ----------------------------------------------------------

  tamperAttack();

  tamperAttacks++;

  delay(2500);


  // ----------------------------------------------------------
  // 5. WRONG KEY ATTACK
  // ----------------------------------------------------------

  wrongKeyAttack();

  delay(2500);


  // ----------------------------------------------------------
  // 6. UNAUTHORIZED DEVICE
  // ----------------------------------------------------------

  unauthorizedDeviceAttack();

  delay(2500);


  // ----------------------------------------------------------
  // 7. SECURITY REPORT
  // ----------------------------------------------------------

  securityReport();

  delay(5000);
}