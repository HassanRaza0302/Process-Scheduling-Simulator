import json
import socket
import subprocess
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
BACKEND = PROJECT_ROOT / "build" / "engine" / "scheduler"

TIMEOUT = 30
MAX_REQUEST_SIZE = 64 * 1024

ALGORITHMS = (
    "FCFS",
    "SJF",
    "SRTN",
    "Priority",
    "RR",
    "MLFQ",
)


class SimulationError(Exception):
    """Raised when a simulation cannot be completed."""


def send_request(request):
    if not BACKEND.is_file():
        raise SimulationError(
            "Backend executable not found. Run make first."
        )

    message = json.dumps(
        request,
        separators=(",", ":"),
        allow_nan=False
    ).encode("utf-8")

    if len(message) > MAX_REQUEST_SIZE:
        raise SimulationError("The request is too large.")

    frontend, backend = socket.socketpair(
        socket.AF_UNIX,
        socket.SOCK_STREAM
    )

    process = None

    try:
        frontend.settimeout(TIMEOUT)

        process = subprocess.Popen(
            [str(BACKEND)],
            stdin=backend,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE
        )

        backend.close()

        frontend.sendall(message + b"\n")
        frontend.shutdown(socket.SHUT_WR)

        chunks = []

        while True:
            chunk = frontend.recv(65536)

            if not chunk:
                break

            chunks.append(chunk)

            if chunk.endswith(b"\n"):
                break

        _, stderr = process.communicate(timeout=TIMEOUT)

        if process.returncode != 0:
            details = stderr.decode(
                "utf-8", errors="replace"
            ).strip()

            raise SimulationError(
                details or "The scheduling backend stopped unexpectedly."
            )

        if not chunks:
            raise SimulationError(
                "The backend returned an empty response."
            )

        response = json.loads(b"".join(chunks))

        if not isinstance(response, dict):
            raise SimulationError("Unexpected response format.")

        if response.get("version") != 1:
            raise SimulationError("Unsupported protocol version.")

        if response.get("ok") is not True:
            raise SimulationError(
                response.get("error", "Simulation failed.")
            )

        if not isinstance(response.get("results"), list):
            raise SimulationError("Missing simulation results.")

        return response

    except (socket.timeout, subprocess.TimeoutExpired) as exc:
        raise SimulationError(
            "The simulation took too long to complete."
        ) from exc

    except (json.JSONDecodeError, UnicodeDecodeError) as exc:
        raise SimulationError(
            "The backend returned invalid JSON."
        ) from exc

    except OSError as exc:
        raise SimulationError(
            f"Communication failed: {exc}"
        ) from exc

    finally:
        frontend.close()
        backend.close()

        if process is not None:
            if process.poll() is None:
                process.kill()

            process.wait()

            if process.stderr is not None:
                process.stderr.close()


def run_algorithm(algorithm, processes, quantum=2,
                  priority_mode="nonpreemptive",
                  aging_interval=0):
    if algorithm not in ALGORITHMS:
        raise SimulationError(
            f"Unknown algorithm: {algorithm}"
        )

    request = {
        "version": 1,
        "mode": "single",
        "algorithm": algorithm,
        "quantum": quantum,
        "priority_mode": priority_mode,
        "aging_interval": aging_interval,
        "processes": processes,
    }

    response = send_request(request)

    if response.get("mode") != "single":
        raise SimulationError("Unexpected simulation mode.")

    if len(response["results"]) != 1:
        raise SimulationError("Expected one simulation result.")

    return response["results"][0]


def compare_all(processes, quantum=2,
                priority_mode="nonpreemptive",
                aging_interval=0):
    request = {
        "version": 1,
        "mode": "compare",
        "quantum": quantum,
        "priority_mode": priority_mode,
        "aging_interval": aging_interval,
        "processes": processes,
    }

    response = send_request(request)

    if response.get("mode") != "compare":
        raise SimulationError("Unexpected comparison mode.")

    if len(response["results"]) != len(ALGORITHMS):
        raise SimulationError(
            "Incomplete algorithm comparison."
        )

    return response
