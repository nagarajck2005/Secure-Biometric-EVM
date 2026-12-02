# Secure Biometric EVM V2.0 — Virtual Engineering Lab

A standalone, offline, browser-based educational simulator of the academic biometric EVM project. All voters, candidates, ballots and biometric outcomes are fictional. This is a conceptual demonstration, not a real election system, a verified security implementation or a live hardware interface.

## Start

Download this folder (or the release ZIP), then open `index.html` in a modern browser. No Python server, dependencies, network access, real webcam, fingerprint reader or login are required. Use **Auto demo** for an interview walkthrough, or use **Fill ID → Enter → Scan fingerprint → Scan face → Select candidate → Confirm mock vote**. Sound is initially off; enable it with the Sound button if desired. Fullscreen depends on browser support. The three language options translate the main interface, status messages and event log; standard hardware terms and candidate identifiers remain unchanged.

## Five synchronized views

- Polling booth: stylized SVG voter movement, virtual sensors and ballot unit lock.
- Biometrics: synthetic fingerprint and face graphics, animated scanning and outcomes.
- Electronics: conceptual signal-flow animation between the Arduino Uno, keypad, fingerprint reader, ESP32-CAM, LCD, buzzer/LEDs and EEPROM.
- Memory: illustrative regions and pending/recovered transaction indication; not a physical address map.
- Counting: aggregate fictional results, ties and no-ballot handling, visible in the interface only after closing the mock election.

## Scenarios and controls

The scenario selector includes valid voter, invalid ID, fingerprint mismatch, face mismatch, duplicate voter, camera unavailable, fingerprint sensor unavailable, communication timeout, storage failure, simulated power loss during commit and cancellation. Fill ID selects a suitable fictional ID; for duplicate testing, first record a mock vote. In the cancellation scenario, select a choice and press Cancel ballot. In the power-interruption scenario, the pending virtual transaction completes once when Restore power is pressed. You can also interrupt power manually during authentication or a pending commit. The auto demo presents a successful vote, a rejected repeat voter, a simulated interrupted transaction and recovery, then closes the mock election and shows aggregate counts. Register fictional voter generates a new numbered ID, up to 20 demo voters. Reset clears the session after confirmation.

## What is original and what is new?

The original repository documents an Arduino Uno / ESP32-CAM / fingerprint prototype with ID entry, sequential verification, LCD, LEDs, buzzer, duplicate-vote logic and EEPROM journal recovery. V2 is an independent AI-assisted portfolio addition with an in-memory teaching model, animated visualizations and fictional scenarios. It does not alter the original Arduino firmware, HTML demo or Flask backend. Its recovery state machine is not a byte-for-byte implementation of the original EEPROM journal, and the original hardware was not retested. No third-party camera firmware or biometric data is included.

## Privacy and limitations

- No camera/microphone/fingerprint capture, actual voter records, credentials, remote service or persistent storage. All state disappears on reload. Virtual power interruption is an in-page state change, not a real power loss.
- The visible event log excludes identifiers and candidate choices. The mock transaction briefly holds a fictional voter ID and candidate index in memory, then clears that pending record. This is not a cryptographic anonymity or secure voting guarantee. Browser developer tools can inspect or modify client-side state and counts; pre-close hiding is a presentation feature only.
- LCD graphics preview the message, not exact 16-character hardware line wrapping. Stylized SVG illustrations are not photos, certified electrical schematics or measurements. Audio synthesis and toggles are implemented; physical audibility has not been independently checked.
- Automated checks validate modeled behavior and Chromium UI, not election security, biometric accuracy, physical sensors, actual EEPROM writes, localization quality or cross-browser certification. Do not use the simulator for real elections.

## Verification

The built-in **Run self-checks** button executes 22 isolated state-model/dictionary checks without modifying the user's demo session. `tests/test_browser.py` exercises the actual HTML in headless Chromium. It checks scenario outcomes, animation state, power recovery, count gating, language switching, responsive widths (320/375 px), audio controls, fullscreen, automatic demo, reset, runtime errors, network requests, and source-level absence of persistent storage calls. Browser navigation was restricted in the test environment, so the file contents were loaded with Playwright `set_content` instead of direct file navigation. The final run passed 55/55 integration assertions (including the built-in 22-check suite).

Run the browser test from this folder:

```sh
python -m pip install playwright
python -m playwright install chromium
python tests/test_browser.py
```

Optional: set `CHROMIUM_PATH` to a locally installed Chromium executable. `tests/results.txt` records the actual test output. The test uses a virtual browser clock for repeatability. Desktop and mobile preview PNGs in the downloadable package are captured from the simulator, not the real prototype.
