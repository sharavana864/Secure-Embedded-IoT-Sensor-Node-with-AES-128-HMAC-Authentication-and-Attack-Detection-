# 🔐 Secure Embedded IoT Sensor Security System

> **AES-128 Encryption • HMAC-SHA256 Authentication • Replay Protection
> • Tamper Detection • Device Authentication**

A security-focused embedded IoT prototype developed and simulated using
**ESP32, DHT22, and Wokwi**.

This project demonstrates how sensor data can be converted into a
structured packet, encrypted using AES-128, authenticated using
HMAC-SHA256, and protected against common communication attacks such as
**replay, tampering, unauthorized-device access, and authentication-key
mismatch**.

------------------------------------------------------------------------

## 📌 Project Overview

IoT sensor nodes continuously generate data that may be transmitted
across networks. If this data is sent without protection, an attacker
may be able to:

-   Read sensitive sensor information.
-   Modify transmitted values.
-   Replay previously captured valid packets.
-   Pretend to be an authorized device.
-   Send packets generated with an invalid authentication key.

This project implements a compact embedded security pipeline to
demonstrate how these threats can be detected.

### Core Pipeline

``` text
                  ┌──────────────┐
                  │    DHT22     │
                  │ Temperature  │
                  │  & Humidity  │
                  └──────┬───────┘
                         │
                         ▼
                 ┌───────────────┐
                 │     ESP32     │
                 │               │
                 │ Packetization │
                 └───────┬───────┘
                         │
                         ▼
                  ┌────────────┐
                  │  AES-128   │
                  │ Encryption │
                  └─────┬──────┘
                        │
                        ▼
                 ┌──────────────┐
                 │ HMAC-SHA256  │
                 │ Authentication│
                 └──────┬───────┘
                        │
                        ▼
                 Secure Data Frame
                        │
                        ▼
                 ┌──────────────┐
                 │   Security   │
                 │ Verification │
                 └──────┬───────┘
                        │
          ┌─────────────┼─────────────┐
          ▼             ▼             ▼
      Authenticate   Replay Check   Device Check
          │             │             │
          └─────────────┼─────────────┘
                        ▼
                 ┌──────────────┐
                 │ AES-128      │
                 │ Decryption   │
                 └──────┬───────┘
                        │
                        ▼
                 Verified Sensor Data
```

------------------------------------------------------------------------

# 🎯 Objectives

The project is designed to demonstrate the following embedded-security
concepts:

1.  Acquire real-time temperature and humidity data.
2.  Convert sensor readings into a fixed-format embedded packet.
3.  Encrypt the packet using **AES-128**.
4.  Generate an **HMAC-SHA256 authentication tag**.
5.  Verify packet integrity before accepting data.
6.  Detect replayed packets using sequence counters.
7.  Detect modified/tampered ciphertext.
8.  Reject packets from unauthorized device IDs.
9.  Demonstrate authentication failure using an incorrect authentication
    key.
10. Maintain a basic security-event counter/report.

------------------------------------------------------------------------

# 🧩 Hardware & Software

## Hardware

  Component   Purpose
  ----------- ---------------------------------
  ESP32       Main embedded controller
  DHT22       Temperature and humidity sensor

The project is currently simulated, so no physical hardware is required.

## Software / Tools

-   **Wokwi** --- online embedded simulation
-   **Arduino C/C++** --- firmware
-   **mbedTLS** --- AES and SHA-256 cryptographic functions
-   **GitHub** --- project version control and documentation

------------------------------------------------------------------------

# 📂 Repository Structure

``` text
Secure-Embedded-IoT-Security/
│
├── diagram.json
│   └── Wokwi circuit/simulation configuration
│
├── sketch.ino
│   └── Main ESP32 firmware
│
├── libraries.txt
│   └── Library dependencies used by the Wokwi project
│
├── wokwi-project.txt
│   └── Wokwi project configuration information
│
└── README.md
    └── Project documentation
```

------------------------------------------------------------------------

# ⚙️ System Architecture

## 1. Sensor Acquisition

The DHT22 provides:

-   Temperature
-   Relative humidity

The ESP32 reads these values periodically.

Example:

``` text
Temperature = 28.4 °C
Humidity    = 64.2 %
```

------------------------------------------------------------------------

## 2. Sensor Packet Formation

Instead of encrypting an unstructured string, the firmware creates a
fixed-size packet.

### Packet structure

``` text
┌────────────┬────────────┬──────────────┬──────────┬────────────┐
│ Device ID  │ Counter    │ Temperature  │ Humidity │ Message    │
│ 4 bytes    │ 4 bytes    │ 2 bytes     │ 2 bytes  │ Type       │
└────────────┴────────────┴──────────────┴──────────┴────────────┘
                                      + reserved bytes
```

The packet is exactly **16 bytes**, matching the AES block size used by
the implementation.

Example logical contents:

``` text
Device ID  : ESP1
Counter    : 7
Temperature: 28.4 °C
Humidity   : 64.2 %
```

Temperature and humidity are stored as scaled integers to avoid
unnecessary floating-point storage inside the fixed packet.

------------------------------------------------------------------------

# 🔒 3. AES-128 Encryption

The 16-byte sensor packet is encrypted using **AES-128**.

Conceptually:

``` text
Plaintext Packet
       +
  AES-128 Key
       │
       ▼
 AES Encryption
       │
       ▼
Ciphertext
```

The plaintext sensor values are therefore not directly exposed in the
encrypted representation.

The simulation prints the ciphertext in hexadecimal format.

Example:

``` text
AES CIPHERTEXT:
22 7F AA DE A3 DA 92 D4 ...
```

------------------------------------------------------------------------

# 🛡️ 4. HMAC-SHA256 Authentication

Encryption alone is not sufficient for this demonstration because
encryption primarily provides confidentiality.

The project therefore generates an authentication tag using
**HMAC-SHA256**.

The authentication input covers:

``` text
Counter + Ciphertext
```

The resulting HMAC is truncated to an **8-byte authentication tag** for
this educational embedded prototype.

Conceptually:

``` text
Counter + Ciphertext
          │
          ▼
     HMAC-SHA256
          │
          ▼
 Authentication Tag
```

At the receiving/verification stage, the tag is calculated again.

If the received and calculated tags do not match:

``` text
AUTHENTICATION FAILED
PACKET REJECTED
```

------------------------------------------------------------------------

# 🔁 5. Replay Attack Protection

Every packet contains a monotonically increasing counter.

Example:

``` text
Packet 0
Packet 1
Packet 2
Packet 3
Packet 4
```

The receiver remembers the latest accepted counter.

If an attacker captures Packet 2 and sends it again after Packet 4:

``` text
Received Counter = 2
Latest Accepted  = 4

2 <= 4
   ↓
REPLAY DETECTED
   ↓
PACKET REJECTED
```

This demonstrates protection against a basic replay scenario.

------------------------------------------------------------------------

# 🧨 6. Tamper Attack Detection

The project deliberately modifies one byte of a valid encrypted frame to
simulate an attacker changing transmitted data.

``` text
Original Ciphertext
        ↓
Attacker modifies byte
        ↓
Modified Ciphertext
        ↓
HMAC verification
        ↓
FAIL
```

Expected result:

``` text
AUTHENTICATION FAILED
DATA HAS BEEN MODIFIED
PACKET REJECTED
```

This demonstrates the role of message authentication in detecting
modification.

------------------------------------------------------------------------

# 🔑 7. Authentication-Key Mismatch

The simulation also creates an invalid authentication tag using a
different key.

Expected result:

``` text
WRONG KEY ATTACK
        ↓
Authentication failure
        ↓
PACKET REJECTED
```

This demonstrates that a party without the shared authentication secret
cannot generate a valid authentication tag.

------------------------------------------------------------------------

# 🚫 8. Unauthorized Device Detection

Every packet contains a device identifier.

Authorized device:

``` text
ESP1
```

An unauthorized device may attempt:

``` text
EXT1
```

Even if the packet is cryptographically valid using the demonstration
key, the device-identity check rejects it:

``` text
UNAUTHORIZED DEVICE
PACKET REJECTED
```

This demonstrates an additional application-level device authorization
layer.

------------------------------------------------------------------------

# 📊 Security Monitoring

The firmware maintains basic security statistics:

``` text
Valid Packets
Replay Attacks
Tamper Attempts
Authentication Failures
Unauthorized Devices
```

A security report is printed periodically to the Wokwi Serial Monitor.

Example:

``` text
======================================
         SECURITY REPORT
======================================
Valid Packets       : 2
Replay Attacks      : 1
Tamper Attempts     : 1
Auth Failures       : 2
Unauthorized Devices: 1
======================================
```

------------------------------------------------------------------------

# 🧪 Simulation Flow

The Wokwi simulation automatically demonstrates several operating
conditions.

### Test 1 --- Normal transmission

``` text
DHT22
 ↓
Packet Creation
 ↓
AES Encryption
 ↓
HMAC Generation
 ↓
Authentication
 ↓
Decryption
 ↓
Packet Accepted
```

Expected:

``` text
ENCRYPTION: OK
AUTHENTICATION: OK
INTEGRITY: OK
PACKET ACCEPTED
```

### Test 2 --- Replay attack

``` text
Old valid packet
       ↓
Retransmission
       ↓
Counter verification
       ↓
Replay detected
       ↓
Rejected
```

### Test 3 --- Tampering

``` text
Valid encrypted packet
       ↓
Byte modified
       ↓
HMAC verification
       ↓
Authentication failure
       ↓
Rejected
```

### Test 4 --- Wrong authentication key

``` text
Invalid authentication tag
       ↓
Verification
       ↓
Authentication failure
       ↓
Rejected
```

### Test 5 --- Unauthorized device

``` text
Unknown Device ID
       ↓
Device verification
       ↓
Unauthorized
       ↓
Rejected
```

------------------------------------------------------------------------

# 🚀 How to Run

## Option 1 --- Wokwi

1.  Open the Wokwi online simulator.
2.  Create/open an ESP32 project.
3.  Copy `sketch.ino` into the project.
4.  Add the required DHT22 circuit using `diagram.json`.
5.  Ensure the required libraries are available.
6.  Start the simulation.
7.  Open the Serial Monitor.
8.  Observe normal packets and simulated security attacks.

The supplied `diagram.json` contains the circuit configuration used by
the simulation.

------------------------------------------------------------------------

# 📌 Important Implementation Note

This project is an **educational embedded-security prototype**, not a
production cryptographic implementation.

The current demonstration uses:

-   AES-128 in **ECB mode**
-   HMAC-SHA256 with an 8-byte truncated tag
-   Static demonstration keys
-   Application-level device identification

For a production IoT system, a stronger design would use an
authenticated-encryption mode such as **AES-GCM**, proper nonce/IV
management, secure key provisioning/storage, anti-rollback handling, and
constant-time verification.

The purpose of this project is to demonstrate the underlying
embedded-security architecture and attack-detection concepts in an
accessible ESP32/Wokwi environment.

------------------------------------------------------------------------

# 🔬 Future Enhancements

The current prototype can be extended toward a real secure IoT
architecture:

### Phase 1 --- Current Prototype

-   [x] DHT22 sensing
-   [x] ESP32 processing
-   [x] Structured packet
-   [x] AES-128 encryption
-   [x] HMAC-SHA256
-   [x] Integrity verification
-   [x] Replay detection
-   [x] Tamper detection
-   [x] Device authentication
-   [x] Security statistics

### Phase 2 --- Networked Embedded System

``` text
ESP32 Sensor Node
        │
        │ Wi-Fi
        ▼
Secure Gateway
        │
        ▼
Dashboard
```

### Phase 3 --- Advanced Security

-   AES-GCM authenticated encryption
-   Secure nonce management
-   Secure key storage
-   Multiple sensor nodes
-   Secure OTA firmware updates
-   Device provisioning
-   Intrusion detection
-   Security event dashboard
-   Real-time attack visualization

------------------------------------------------------------------------

# 🎓 Academic Relevance

This project combines multiple areas of electronics and embedded
engineering:

**Embedded Systems** - ESP32 - GPIO - Sensor interfacing - Firmware
development

**IoT** - Sensor nodes - Data packets - Secure communication
architecture

**Cybersecurity** - Confidentiality - Authentication - Integrity -
Replay protection - Device authorization - Attack simulation

**Cryptography** - AES-128 - HMAC-SHA256 - Symmetric-key concepts -
Authentication tags

**System Design** - Packet architecture - Security state management -
Fault/attack handling - Event monitoring

------------------------------------------------------------------------

# 🏷️ Suggested Project Title

### **Secure Embedded IoT Sensor Node with AES Encryption, Authentication and Attack Detection**

Alternative technical title:

### **Design and Simulation of a Cryptographically Secure ESP32-Based IoT Sensor System**

------------------------------------------------------------------------

# 📜 Project Status

**Status:** Prototype / Simulation Complete

**Platform:** Wokwi

**Controller:** ESP32

**Sensor:** DHT22

**Encryption:** AES-128

**Authentication:** HMAC-SHA256

**Security Features:** Replay Detection, Tamper Detection, Device
Authentication

------------------------------------------------------------------------

## 👨‍💻 Author

**Sharavana Kumar**

Electronics Engineering --- VLSI Design & Technology

------------------------------------------------------------------------

## ⭐ Key Takeaway

This project demonstrates that an embedded sensor node should not simply
collect and transmit data. A secure IoT node must also consider:

``` text
                 SENSOR DATA
                      │
                      ▼
                PACKETIZATION
                      │
                      ▼
                 ENCRYPTION
                      │
                      ▼
               AUTHENTICATION
                      │
                      ▼
             SECURE TRANSMISSION
                      │
                      ▼
              SECURITY CHECKS
                /     |      \
               /      |       \
          Replay   Tamper   Device
          Check    Check    Check
               \      |       /
                \     |      /
                     ▼
                  ACCEPT
                     OR
                  REJECT
```

The project therefore focuses not only on **encrypting data**, but on
building a small embedded security architecture around the sensor node.
