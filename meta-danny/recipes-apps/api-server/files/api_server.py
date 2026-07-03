from flask import Flask, request, jsonify
import socket

SOCKET_PATH = "/run/led-daemon.sock"
app = Flask(__name__)

def send_command(cmd):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.connect(SOCKET_PATH)
        s.sendall((cmd + "\n").encode())
        return s.recv(128).decode().strip()

@app.route("/led/status", methods=["GET"])
def status():
    result = send_command("STATUS")
    return jsonify({"status": result})

@app.route("/led/start", methods=["POST"])
def start():
    result = send_command("START")
    return jsonify({"status": result})

@app.route("/led/stop", methods=["POST"])
def stop():
    result = send_command("STOP")
    return jsonify({"status": result})

@app.route("/led/blink", methods=["POST"])
def blink():
    data = request.get_json()         # {"act_ms": 200, "pwr_ms": 1000}
    act_ms = data["act_ms"]
    pwr_ms = data["pwr_ms"]
    result_act = send_command(f"SET_ACT_MS {act_ms}")
    result_pwr = send_command(f"SET_PWR_MS {pwr_ms}")
    return jsonify({"act": result_act, "pwr": result_pwr})

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)