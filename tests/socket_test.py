import json
import socket
import subprocess
from pathlib import Path

PROJECT_DIR = Path(__file__).resolve().parents[1]
BACKEND = PROJECT_DIR / "build" / "socket_test"


def test_communication():
    print("\nInter-process communication test")
    print("--------------------------------")

    frontend, backend = socket.socketpair(
        socket.AF_UNIX, socket.SOCK_STREAM
    )

    with frontend, backend:
        frontend.settimeout(5)

        request = {"command": "start"}
        message = json.dumps(request, separators=(",", ":"))

        frontend.sendall((message + "\n").encode())
        print("Python sent a simulation request.")

        subprocess.run(
            [str(BACKEND)],
            stdin=backend,
            stdout=backend,
            timeout=5,
            check=True
        )

        backend.close()

        with frontend.makefile("r") as stream:
            response = json.loads(stream.readline())

        print("C backend returned a response.\n")

        print(f"Process ID: P{response['pid']}")
        print(f"State: {response['state']}")
        print(f"Remaining time: {response['remaining']}")
        print(f"Simulation time: {response['time']}")

        expected = {
            "pid": 1,
            "state": "Running",
            "remaining": 4,
            "time": 1
        }

        if response != expected:
            raise ValueError("Unexpected simulation data.")

        print("\nResult: Passed\n")


if __name__ == "__main__":
    test_communication()
