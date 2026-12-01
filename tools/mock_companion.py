"""Mock Companion App for TFT35Deck over USB-TTL (115200 baud NDJSON).
Usage: python tools/mock_companion.py COM5
"""
import sys
import time
import json
import threading
import serial  # pip install pyserial


def reader_thread(ser):
    while True:
        try:
            line = ser.readline().decode("utf-8", errors="replace").strip()
            if line:
                print(f"[TFT -> PC] {line}")
        except Exception as exc:
            print("Read error:", exc)
            break


def main():
    if len(sys.argv) < 2:
        print("Usage: python tools/mock_companion.py <COM_PORT>")
        sys.exit(1)

    port = sys.argv[1]
    ser = serial.Serial(port, 115200, timeout=0.5)
    print(f"Connected to {port} @ 115200 baud")

    t = threading.Thread(target=reader_thread, args=(ser,), daemon=True)
    t.start()

    step = 0
    while True:
        step += 1
        pkt_sys = {
            "t": "sys",
            "cpu": 20 + (step * 7) % 65,
            "ram": 52 + (step * 3) % 20,
            "gpu": 15 + (step * 5) % 55,
            "tmp": 48 + (step * 2) % 22,
        }
        ser.write((json.dumps(pkt_sys) + "\n").encode("utf-8"))

        if step % 15 == 5:
            pkt_agent = {
                "t": "agent",
                "id": "a1",
                "name": "Coder",
                "st": "wait",
                "msg": "Run git push origin main?",
            }
            ser.write((json.dumps(pkt_agent) + "\n").encode("utf-8"))
        elif step % 15 == 10:
            pkt_notif = {
                "t": "notify",
                "app": "GitHub",
                "title": "Build Passed",
                "body": "All checks green on main",
            }
            ser.write((json.dumps(pkt_notif) + "\n").encode("utf-8"))

        time.sleep(1.0)


if __name__ == "__main__":
    main()
