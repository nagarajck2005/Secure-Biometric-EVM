"""
register.py — Register voter face via webcam
Usage: python register.py
"""

import cv2, os, sys

FACES_DIR = "faces"
os.makedirs(FACES_DIR, exist_ok=True)

def register(name: str = None):
    if not name:
        name = input("Enter voter name: ").strip()
    if not name:
        print("[ERROR] Name cannot be empty.")
        return

    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        print("[ERROR] Cannot open webcam.")
        return

    face_cascade = cv2.CascadeClassifier(
        cv2.data.haarcascades + "haarcascade_frontalface_default.xml"
    )

    print(f"[INFO] Webcam started — registering: {name}")
    print("[INFO] Press SPACE to capture | ESC to cancel")

    captured = False
    while True:
        ret, frame = cap.read()
        if not ret:
            break

        gray   = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        faces  = face_cascade.detectMultiScale(gray, 1.1, 5, minSize=(80, 80))

        for (x, y, w, h) in faces:
            cv2.rectangle(frame, (x, y), (x+w, y+h), (0, 255, 100), 2)
            cv2.putText(frame, "FACE DETECTED", (x, y-10),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 100), 2)

        cv2.putText(frame, f"Registering: {name}", (10, 28),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 220, 255), 2)
        cv2.putText(frame, "SPACE=capture  ESC=cancel", (10, frame.shape[0]-12),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (180, 180, 180), 1)
        cv2.imshow("Register Voter", frame)

        key = cv2.waitKey(1) & 0xFF
        if key == 27:   # ESC
            print("[INFO] Registration cancelled.")
            break
        if key == 32:   # SPACE
            if len(faces) == 0:
                print("[WARNING] No face detected — try again.")
                continue
            path = os.path.join(FACES_DIR, f"{name}.jpg")
            cv2.imwrite(path, frame)
            print(f"[SUCCESS] Face saved → {path}")
            captured = True
            break

    cap.release()
    cv2.destroyAllWindows()

    if captured:
        print(f"[SUCCESS] {name} registered successfully.")
    return captured


if __name__ == "__main__":
    name = sys.argv[1] if len(sys.argv) > 1 else None
    register(name)
