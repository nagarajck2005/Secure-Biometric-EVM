# Secure Biometric EVM

An academic embedded-systems prototype demonstrating electronic voting with fingerprint authentication, camera-based face verification and local vote storage.

## Overview

The project integrates Arduino Uno, ESP32-CAM, a fingerprint sensor, a keypad and an LCD to demonstrate a sequential voter-authentication and voting workflow.

## Features

- Fingerprint authentication and camera-based face verification
- Duplicate-vote prevention in the demonstration workflow
- EEPROM-based local storage
- Offline-first design
- Embedded hardware and firmware integration

## System architecture

```mermaid
flowchart TD
    A[Keypad and LCD] <--> B[Arduino Uno]
    C[Fingerprint sensor] <--> B
    B <--> D[ESP32-CAM]
    B <--> E[EEPROM]
```

## Technologies

Arduino Uno, ESP32-CAM, fingerprint sensor, Arduino IDE, C/C++ and EEPROM.

## Source code and credits

Firmware release is pending privacy and third-party license review. The camera implementation contains Espressif copyright and Apache-2.0 notices. A possible intermediate source is [ESP32-OV3660-Camera](https://github.com/abbuba/ESP32-OV3660-Camera), but its exact relationship and redistribution permissions have not been verified.

Passwords, administrative credentials, personal voter records and biometric data are excluded from this public repository.

## Scope and limitations

This project is an academic proof of concept, not a certified or independently security-audited election system. It is not intended for real election deployment.
