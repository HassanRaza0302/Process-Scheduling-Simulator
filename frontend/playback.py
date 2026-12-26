"""Reconstruct scheduling progress from the backend timeline."""

from bisect import bisect_right


class PlaybackEngine:

    SPEEDS = (0.25, 0.5, 1.0, 2.0, 4.0)

    def __init__(self, result):
        self.result = result
        self.timeline = result["timeline"]
        self.processes = result["processes"]
        self.total_time = result["total_time"]
        self.algorithm = result["algorithm"]

        self.current_time = 0
        self.speed = 1.0
        self.playing = False

        self.block_starts = [
            block["start"] for block in self.timeline
        ]

        self.execution = {
            p["pid"]: {
                "starts": [],
                "ends": [],
                "cumulative": [0],
            }
            for p in self.processes
        }

        for block in self.timeline:
            pid = block["pid"]

            if pid == 0:
                continue

            history = self.execution[pid]

            history["starts"].append(block["start"])
            history["ends"].append(block["end"])

            duration = block["end"] - block["start"]

            history["cumulative"].append(
                history["cumulative"][-1] + duration
            )

    @property
    def finished(self):
        return self.current_time >= self.total_time

    @property
    def progress(self):
        if self.total_time <= 0:
            return 0.0

        return self.current_time / self.total_time

    @property
    def delay(self):
        return 0.6 / self.speed

    def play(self):
        if self.finished:
            self.current_time = 0

        self.playing = True

    def pause(self):
        self.playing = False

    def reset(self):
        self.current_time = 0
        self.playing = False

    def set_speed(self, speed):
        speed = float(speed)

        if speed not in self.SPEEDS:
            raise ValueError("Unsupported playback speed.")

        self.speed = speed

    def seek(self, time):
        self.current_time = max(
            0,
            min(int(time), self.total_time)
        )

        if self.finished:
            self.playing = False

    def step_forward(self):
        self.pause()
        self.seek(self.current_time + 1)

    def step_backward(self):
        self.pause()
        self.seek(self.current_time - 1)

    def tick(self):
        if self.playing and not self.finished:
            self.seek(self.current_time + 1)

    def current_block(self):
        if self.finished or not self.timeline:
            return None

        index = bisect_right(
            self.block_starts,
            self.current_time
        ) - 1

        if index < 0:
            return None

        block = self.timeline[index]

        if block["start"] <= self.current_time < block["end"]:
            return block

        return None

    def running_pid(self):
        block = self.current_block()

        if block is None or block["pid"] == 0:
            return None

        return block["pid"]

    def current_queue(self):
        block = self.current_block()

        if block is None:
            return -1

        return block["queue_level"]

    def executed_time(self, pid):
        history = self.execution[pid]

        completed = bisect_right(
            history["ends"],
            self.current_time
        )

        executed = history["cumulative"][completed]

        if completed < len(history["starts"]):
            start = history["starts"][completed]

            if self.current_time > start:
                executed += self.current_time - start

        return executed

    def remaining_time(self, process):
        executed = self.executed_time(process["pid"])

        return max(0, process["burst"] - executed)

    def process_state(self, process):
        if self.current_time < process["arrival"]:
            return "New"

        if self.current_time >= process["completion"]:
            return "Terminated"

        if self.running_pid() == process["pid"]:
            return "Running"

        return "Ready"

    def process_snapshot(self):
        snapshot = []

        for process in self.processes:
            pid = process["pid"]
            burst = process["burst"]
            executed = self.executed_time(pid)
            remaining = burst - executed

            elapsed = max(
                0,
                min(self.current_time, process["completion"])
                - process["arrival"]
            )

            waiting = max(0, elapsed - executed)

            snapshot.append({
                "pid": pid,
                "arrival": process["arrival"],
                "burst": burst,
                "priority": process["priority"],
                "state": self.process_state(process),
                "executed": executed,
                "remaining": remaining,
                "waiting": waiting,
                "progress": executed / burst if burst else 0,
                "completion": (
                    process["completion"]
                    if self.current_time >= process["completion"]
                    else None
                ),
            })

        return snapshot

    def ready_processes(self):
        return [
            p for p in self.process_snapshot()
            if p["state"] == "Ready"
        ]

    def completed_processes(self):
        return [
            p for p in self.process_snapshot()
            if p["state"] == "Terminated"
        ]

    def visible_timeline(self):
        visible = []

        for block in self.timeline:
            if block["start"] >= self.current_time:
                break

            visible.append({
                **block,
                "end": min(
                    block["end"],
                    self.current_time
                ),
            })

        return visible

    def cpu_utilization(self):
        if self.current_time == 0:
            return 0.0

        busy = sum(
            self.executed_time(p["pid"])
            for p in self.processes
        )

        return busy / self.current_time * 100

    def status_message(self):
        if self.finished:
            return "All processes have completed."

        block = self.current_block()

        if block is None or block["pid"] == 0:
            return "CPU is idle. Waiting for the next arrival."

        pid = block["pid"]

        process = next(
            p for p in self.processes
            if p["pid"] == pid
        )

        remaining = self.remaining_time(process)

        if self.algorithm == "FCFS":
            return (
                f"P{pid} is running in arrival order. "
                f"{remaining} time units remaining."
            )

        if self.algorithm == "SJF":
            return (
                f"P{pid} was selected for its shortest "
                f"available burst time."
            )

        if self.algorithm == "SRTN":
            return (
                f"P{pid} has the shortest remaining time "
                f"of {remaining} units."
            )

        if self.algorithm == "Priority":
            return (
                f"P{pid} was selected with priority "
                f"{process['priority']}."
            )

        if self.algorithm == "RR":
            return (
                f"P{pid} is using its CPU time slice. "
                f"Quantum: {self.result['quantum']}."
            )

        if self.algorithm == "MLFQ":
            return (
                f"P{pid} is executing in queue "
                f"Q{block['queue_level']}."
            )

        return f"P{pid} is running."

    def ordered_ready_queue(self):
        ready = self.ready_processes()

        original_order = {
            p["pid"]: index
            for index, p in enumerate(self.processes)
        }

        def arrival_key(p):
            return (
                p["arrival"],
                original_order[p["pid"]],
            )

        if self.algorithm == "FCFS":
            return sorted(ready, key=arrival_key)

        if self.algorithm == "SJF":
            return sorted(
                ready,
                key=lambda p: (
                    p["burst"],
                    p["arrival"],
                    original_order[p["pid"]],
                ),
            )

        if self.algorithm == "SRTN":
            return sorted(
                ready,
                key=lambda p: (
                    p["remaining"],
                    p["arrival"],
                    original_order[p["pid"]],
                ),
            )

        if self.algorithm == "Priority":
            return sorted(
                ready,
                key=lambda p: (
                    p["priority"],
                    p["arrival"],
                    original_order[p["pid"]],
                ),
            )

        if self.algorithm == "RR":
            def queue_position(p):
                history = self.execution[p["pid"]]

                completed_slices = bisect_right(
                    history["ends"],
                    self.current_time,
                )

                if completed_slices == 0:
                    return (
                        p["arrival"],
                        0,
                        original_order[p["pid"]],
                    )

                last_end = history["ends"][completed_slices - 1]

                return (
                    last_end,
                    1,
                    original_order[p["pid"]],
                )

            return sorted(ready, key=queue_position)

        # MLFQ needs separate queue histories for exact ordering.
        return sorted(ready, key=lambda p: p["pid"])
