# Web simulation

This folder contains the original Python backend and the HTML/CSS/JavaScript interface with fictional voter labels. Saved records and face images are excluded.

The frontend demonstrates the voting workflow and simulated fingerprint matching. The backend includes local webcam face registration and verification and JSON-based demonstration storage.

Dependencies are listed in requirements.txt. The Python files match the original archive byte for byte and were syntax checked. Full application and webcam tests have not been performed.

## Privacy and limitations

This is a local academic proof of concept, not a production voting application. The original backend lacks production authentication and access controls and uses Flask debug mode. Do not deploy it publicly or use real voter records. The ignore rules exclude local data, face images, caches and environment files.
