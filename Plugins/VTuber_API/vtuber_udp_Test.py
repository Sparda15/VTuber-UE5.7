import json
import math
import socket
import time
from typing import Any


TARGET_IP = "127.0.0.1"
TARGET_PORT = 11573
SEND_FPS = 30.0


def build_frame(elapsed: float) -> dict[str, Any]:
    blink = 1.0 if math.sin(elapsed * 2.5) > 0.97 else 0.0

    return {
        "hasFace": True,
        "yaw": math.sin(elapsed) * 30.0,
        "pitch": math.sin(elapsed * 0.7) * 15.0,
        "roll": math.sin(elapsed * 0.4) * 10.0,
        "jaw": (math.sin(elapsed * 2.0) + 1.0) * 0.5,
        "blinkL": blink,
        "blinkR": blink,
        "smile": (math.sin(elapsed * 0.5) + 1.0) * 0.5,
    }


def main() -> None:
    target = (TARGET_IP, TARGET_PORT)
    frame_interval = 1.0 / SEND_FPS

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    start_time = time.perf_counter()

    print(f"Enviando tracking UDP a {TARGET_IP}:{TARGET_PORT}")
    print("Pulsa Ctrl+C para detenerlo.")

    try:
        while True:
            loop_start = time.perf_counter()
            elapsed = loop_start - start_time

            frame = build_frame(elapsed)
            payload = json.dumps(
                frame,
                separators=(",", ":"),
                ensure_ascii=False,
            ).encode("utf-8")

            try:
                sock.sendto(payload, target)
            except OSError as error:
                print(f"Error enviando paquete UDP: {error}")
                time.sleep(1.0)
                continue

            processing_time = time.perf_counter() - loop_start
            remaining_time = frame_interval - processing_time

            if remaining_time > 0.0:
                time.sleep(remaining_time)

    except KeyboardInterrupt:
        print("\nEnvío detenido.")

        disconnect_frame = {
            "hasFace": False,
            "yaw": 0.0,
            "pitch": 0.0,
            "roll": 0.0,
            "jaw": 0.0,
            "blinkL": 0.0,
            "blinkR": 0.0,
            "smile": 0.0,
        }

        try:
            sock.sendto(
                json.dumps(
                    disconnect_frame,
                    separators=(",", ":"),
                ).encode("utf-8"),
                target,
            )
        except OSError:
            pass

    finally:
        sock.close()


if __name__ == "__main__":
    main()