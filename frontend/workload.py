"""Process input validation and workload management."""

MAX_PROCESSES = 100
MAX_TIME = 1_000_000
MAX_INTEGER = 2_147_483_647


def sample_workload():
    return [
        {"pid": 1, "arrival": 0, "burst": 8, "priority": 3},
        {"pid": 2, "arrival": 1, "burst": 4, "priority": 1},
        {"pid": 3, "arrival": 2, "burst": 6, "priority": 4},
        {"pid": 4, "arrival": 3, "burst": 2, "priority": 2},
        {"pid": 5, "arrival": 4, "burst": 3, "priority": 0},
    ]


def next_pid(processes):
    used = {p["pid"] for p in processes}

    pid = 1

    while pid in used:
        pid += 1

    return pid


def read_integer(value, name, minimum):
    try:
        raw = str(value).strip()

        if not raw:
            raise ValueError

        number = int(raw)

    except (ValueError, TypeError):
        raise ValueError(
            f"{name} must be a whole number."
        ) from None

    if number < minimum:
        raise ValueError(
            f"{name} must be at least {minimum}."
        )

    if number > MAX_INTEGER:
        raise ValueError(
            f"{name} is too large."
        )

    return number


def validate_process(processes, pid, arrival, burst,
                     priority, editing_pid=None):

    pid = read_integer(pid, "Process ID", 1)
    arrival = read_integer(arrival, "Arrival time", 0)
    burst = read_integer(burst, "Burst time", 1)
    priority = read_integer(priority, "Priority", 0)

    if editing_pid is None and len(processes) >= MAX_PROCESSES:
        raise ValueError("The workload limit is 100 processes.")

    for process in processes:
        if (process["pid"] == pid
                and process["pid"] != editing_pid):
            raise ValueError(f"P{pid} already exists.")

    remaining = [
        p for p in processes
        if p["pid"] != editing_pid
    ]

    total_burst = sum(p["burst"] for p in remaining) + burst

    latest_arrival = max(
        [arrival] + [p["arrival"] for p in remaining]
    )

    if total_burst + latest_arrival > MAX_TIME:
        raise ValueError(
            "The workload exceeds the simulation time limit."
        )

    return {
        "pid": pid,
        "arrival": arrival,
        "burst": burst,
        "priority": priority,
    }


def save_process(processes, pid, arrival, burst,
                 priority, editing_pid=None):

    process = validate_process(
        processes,
        pid,
        arrival,
        burst,
        priority,
        editing_pid,
    )

    if editing_pid is None:
        processes.append(process)
        return

    for index, existing in enumerate(processes):
        if existing["pid"] == editing_pid:
            processes[index] = process
            return

    raise ValueError("The selected process no longer exists.")


def remove_process(processes, pid):
    for index, process in enumerate(processes):
        if process["pid"] == pid:
            processes.pop(index)
            return

    raise ValueError("Process not found.")
