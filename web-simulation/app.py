"""
AI Biometric Voting System — Flask Backend
Run: python app.py
"""

from flask import Flask, request, jsonify, send_from_directory
import json, os

app = Flask(__name__, static_folder=".", static_url_path="")

DATA_DIR  = "data"
VOTES_F   = os.path.join(DATA_DIR, "votes.json")
VOTERS_F  = os.path.join(DATA_DIR, "voters.json")

# ── helpers ──────────────────────────────────────────────
def load_json(path):
    with open(path) as f:
        return json.load(f)

def save_json(path, data):
    with open(path, "w") as f:
        json.dump(data, f, indent=2)

def init_data():
    os.makedirs(DATA_DIR, exist_ok=True)
    os.makedirs("faces", exist_ok=True)
    if not os.path.exists(VOTES_F):
        save_json(VOTES_F, {"Party A": 0, "Party B": 0, "Party C": 0, "NOTA": 0})
    if not os.path.exists(VOTERS_F):
        save_json(VOTERS_F, {})

# ── routes ───────────────────────────────────────────────
@app.route("/")
def index():
    return send_from_directory(".", "index.html")

@app.route("/verify", methods=["POST"])
def verify():
    """Trigger face verification. Returns verified voter name or error.
    Body: {"name": <claimed_username>} (optional but recommended)
    """
    import verify as v
    body = request.get_json() or {}
    claimed_name = body.get("name", "").strip()
    
    result = v.verify_face(claimed_name if claimed_name else None)
    if result["status"] == "verified":
        voters = load_json(VOTERS_F)
        name   = result["name"]
        if voters.get(name) == "voted":
            return jsonify({"status": "already_voted", "name": name})
        return jsonify({"status": "verified", "name": name})
    elif result["status"] == "no_face":
        return jsonify({"status": "no_face"})
    else:
        return jsonify({"status": "denied"})

@app.route("/vote", methods=["POST"])
def vote():
    """Cast vote. Body: {name, party}"""
    body   = request.get_json()
    name   = body.get("name", "").strip()
    party  = body.get("party", "").strip()

    voters = load_json(VOTERS_F)
    votes  = load_json(VOTES_F)

    if voters.get(name) == "voted":
        return jsonify({"status": "already_voted"})
    if party not in votes:
        return jsonify({"status": "invalid_party"})

    votes[party]  += 1
    voters[name]   = "voted"
    save_json(VOTES_F,  votes)
    save_json(VOTERS_F, voters)

    print(f"[SUCCESS] Vote Submitted — {name} → {party}")
    return jsonify({"status": "voted", "votes": votes})

@app.route("/reset", methods=["POST"])
def reset():
    """Wipe all voting data. Called by HTML reset button."""
    # Reset votes
    save_json(VOTES_F, {"Party A": 0, "Party B": 0, "Party C": 0, "NOTA": 0})
    
    # Reset voters
    voters = load_json(VOTERS_F)
    for name in voters:
        voters[name] = False
    save_json(VOTERS_F, voters)
    
    print("[RESET] All voting data cleared")
    return jsonify({"status": "reset_ok"})

@app.route("/results", methods=["GET"])
def results():
    votes  = load_json(VOTES_F)
    winner = max(votes, key=votes.get)
    return jsonify({"votes": votes, "winner": winner})

# ─────────────────────────────────────────────────────────
if __name__ == "__main__":
    init_data()
    print("[INFO] Biometric Voting Server started → http://127.0.0.1:5000")
    app.run(debug=True, port=5000)
