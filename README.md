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

## Web simulation

The [web-simulation folder](web-simulation/) contains the HTML interface, original Python/Flask backend, webcam registration and verification scripts, dependency list and privacy-related ignore rules. It is a separate local academic demonstration; fingerprint matching is simulated in the frontend. See its [documentation](web-simulation/README.md) for limitations.

## Project documentation

- [System architecture diagram](docs/architecture.md) (conceptual illustration, not a prototype photograph)
- [Camera firmware attribution and redistribution status](firmware/ESP32-CAM/README.md)

## Source code and credits

The Arduino Uno firmware is available in [firmware/UNO_EVM_WITH_CAMERA_FIXED](firmware/UNO_EVM_WITH_CAMERA_FIXED/). The public copy replaces the original administrative PIN with a nonfunctional placeholder and uses fictional voter labels. It has not been recompiled or hardware-tested after redaction. ESP32-CAM firmware release remains pending third-party license review. The camera implementation contains Espressif copyright and Apache-2.0 notices. A possible intermediate source is [ESP32-OV3660-Camera](https://github.com/abbuba/ESP32-OV3660-Camera), and its camera_index.h matches the archived file byte for byte. The upstream repository does not declare a repository-wide license, so the full camera module is not redistributed here.

Passwords, administrative credentials, personal voter records and biometric data are excluded from this public repository.

## Scope and limitations

This project is an academic proof of concept, not a certified or independently security-audited election system. It is not intended for real election deployment.
