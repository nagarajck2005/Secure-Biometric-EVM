# System architecture

This is a conceptual diagram of the academic prototype, not a photograph or a verified circuit schematic.

```mermaid
flowchart LR
    subgraph Hardware prototype
        K[Keypad] --> U[Arduino Uno]
        F[Fingerprint sensor] <--> U
        C[OV3660 camera] --- E[ESP32-CAM]
        E <-->|Controller communication| U
        U --> L[LCD]
        U <--> M[EEPROM]
    end
    subgraph Separate web simulation
        H[HTML / CSS / JavaScript] <--> P[Python / Flask]
        P <--> W[Local webcam verification]
        P <--> J[Local demo JSON storage]
    end
```

The web simulation is a separate demonstration, not a verified live connection to the embedded hardware. No genuine prototype photograph was provided. No real voter records or biometric samples are included.
