"""
verify.py — Verify voter via face recognition
Called by app.py → verify_face()
Also runnable standalone: python verify.py
"""

import cv2, os, face_recognition, numpy as np

FACES_DIR  = "faces"
THRESHOLD  = 0.38   # lower = stricter (0.6 is default loose, 0.3 is strict)


def load_known_faces():
    """Load all registered face encodings from faces/ dir."""
    known_enc   = []
    known_names = []

    for fname in os.listdir(FACES_DIR):
        if not fname.lower().endswith((".jpg", ".jpeg", ".png")):
            continue
        path  = os.path.join(FACES_DIR, fname)
        img   = face_recognition.load_image_file(path)
        encs  = face_recognition.face_encodings(img)
        if encs:
            known_enc.append(encs[0])
            known_names.append(os.path.splitext(fname)[0])

    return known_enc, known_names


def verify_face(claimed_name: str = None) -> dict:
    """
    Open webcam, detect + match face.
    If claimed_name is provided, ONLY verify against that user's face.
    If None, match against all registered faces (loose mode).
    
    Returns dict:
      {"status": "verified",  "name": <name>, "distance": <float>}
      {"status": "denied",    "name": None,   "distance": <float>}
      {"status": "no_face",   "name": None,   "distance": None}
      {"status": "no_registered_faces"}
    """
    if claimed_name:
        # Strict mode: verify ONLY against claimed user
        claimed_name = claimed_name.strip()
        path = os.path.join(FACES_DIR, f"{claimed_name}.jpg")
        if not os.path.exists(path):
            print(f"[ERROR] No registered face found for {claimed_name}")
            return {"status": "no_registered_faces"}
        
        img = face_recognition.load_image_file(path)
        encs = face_recognition.face_encodings(img)
        if not encs:
            print(f"[ERROR] Could not encode face for {claimed_name}")
            return {"status": "no_registered_faces"}
        
        known_enc = [encs[0]]
        known_names = [claimed_name]
    else:
        # Loose mode: match against all faces
        known_enc, known_names = load_known_faces()
        if not known_enc:
            print("[ERROR] No registered faces found in faces/")
            return {"status": "no_registered_faces"}

    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        print("[ERROR] Cannot open webcam.")
        return {"status": "no_face"}

    print("[INFO] Webcam started")
    face_cascade = cv2.CascadeClassifier(
        cv2.data.haarcascades + "haarcascade_frontalface_default.xml"
    )

    result    = {"status": "no_face", "name": None, "distance": None}
    max_tries = 60   # ~4 seconds at 15 fps

    for _ in range(max_tries):
        ret, frame = cap.read()
        if not ret:
            break

        gray  = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        faces = face_cascade.detectMultiScale(gray, 1.1, 5, minSize=(80, 80))

        # Draw preview (optional — skip in headless mode)
        try:
            for (x, y, w, h) in faces:
                cv2.rectangle(frame, (x, y), (x+w, y+h), (160, 80, 255), 2)
            cv2.putText(frame, "Verifying voter...", (10, 28),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 220, 255), 2)
            cv2.imshow("Face Verification", frame)
            cv2.waitKey(1)
        except Exception:
            pass

        if len(faces) == 0:
            continue

        print("[INFO] Face detected")
        # Use face_recognition for encoding
        rgb  = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        locs = face_recognition.face_locations(rgb)
        encs = face_recognition.face_encodings(rgb, locs)

        if not encs:
            continue

        enc       = encs[0]
        distances = face_recognition.face_distance(known_enc, enc)
        idx       = int(np.argmin(distances))
        dist      = float(distances[idx])

        if dist < THRESHOLD:
            name = known_names[idx]
            print(f"[SUCCESS] User Verified — {name} (dist={dist:.3f})")
            result = {"status": "verified", "name": name, "distance": dist}
        else:
            if claimed_name:
                print(f"[FAIL] Face mismatch for {claimed_name} (dist={dist:.3f} ≥ {THRESHOLD})")
            else:
                print(f"[FAIL] Access Denied (dist={dist:.3f} ≥ {THRESHOLD})")
            result = {"status": "denied", "name": None, "distance": dist}
        break

    cap.release()
    cv2.destroyAllWindows()
    return result


# ── standalone test ───────────────────────────────────────
if __name__ == "__main__":
    out = verify_face()
    print(out)
