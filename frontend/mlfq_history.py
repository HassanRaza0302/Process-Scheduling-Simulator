"""Reconstruct MLFQ queue positions during simulation playback."""

from collections import deque


QUANTA = (2, 4, 8)
AGING = 10


def _frames(processes, timeline):
    arrivals = deque(
        sorted(processes, key=lambda p: p["arrival"])
    )

    queues = [deque() for _ in QUANTA]

    remaining = {
        p["pid"]: p["burst"]
        for p in processes
    }

    used = {
        pid: 0 for pid in remaining
    }

    entered = {}

    def admit(now):
        while arrivals and arrivals[0]["arrival"] <= now:
            pid = arrivals.popleft()["pid"]
            queues[0].append(pid)

    for block in timeline:
        now = block["start"]
        end = block["end"]

        pid = block["pid"]
        level = block["queue_level"]

        admit(now)

        if pid:
            if not queues[level] or queues[level][0] != pid:
                raise ValueError(
                    f"Queue mismatch at time {now} for P{pid}"
                )

            queues[level].popleft()

        while now < end:
            stop = end

            if arrivals:
                stop = min(stop, arrivals[0]["arrival"])

            for line in queues[1:]:
                for waiting in line:
                    stop = min(
                        stop,
                        entered[waiting] + AGING
                    )

            yield (
                now,
                stop,
                tuple(tuple(line) for line in queues)
            )

            now = stop

            # Apply promotions before returning the CPU job.
            for source in (1, 2):
                line = queues[source]

                for _ in range(len(line)):
                    waiting = line.popleft()

                    if now - entered[waiting] >= AGING:
                        queues[source - 1].append(waiting)

                        entered[waiting] = now
                        used[waiting] = 0

                    else:
                        line.append(waiting)

            if now < end:
                admit(now)

        if pid:
            elapsed = end - block["start"]

            remaining[pid] -= elapsed
            used[pid] += elapsed

            if remaining[pid]:
                entered[pid] = end

                if used[pid] == QUANTA[level]:
                    destination = min(level + 1, 2)

                    queues[destination].append(pid)
                    used[pid] = 0

                else:
                    # Interrupted jobs retain their unused quantum.
                    queues[level].appendleft(pid)


def queues_at(engine):
    now = engine.current_time

    if engine.finished:
        return ((), (), ())

    frame = getattr(engine, "_queue_frame", None)

    if frame is None or now < frame[0]:
        engine._queue_frames = _frames(
            engine.processes,
            engine.timeline,
        )

        frame = next(engine._queue_frames)

    while now >= frame[1]:
        frame = next(engine._queue_frames)

    engine._queue_frame = frame

    return frame[2]
