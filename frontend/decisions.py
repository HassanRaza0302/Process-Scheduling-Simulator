"""Explain scheduling decisions using recorded execution data."""

from bisect import bisect_right

from frontend.mlfq_history import QUANTA


def _units(n):
    return f"{n} unit" if n == 1 else f"{n} units"


def _remaining_at(engine, process, time):
    history = engine.execution[process["pid"]]

    count = bisect_right(history["ends"], time)

    return process["burst"] - history["cumulative"][count]


def _slice_left(engine, index):
    # A higher queue can interrupt a turn several times.
    if not hasattr(engine, "_slice_balance"):
        balances = []
        saved = {}

        for block in engine.timeline:
            pid = block["pid"]
            level = block["queue_level"]

            if not pid:
                balances.append(0)
                continue

            old_level, left = saved.get(pid, (-1, 0))

            if level != old_level or left == 0:
                left = QUANTA[level]

            left -= block["end"] - block["start"]

            saved[pid] = (level, left)
            balances.append(left)

        engine._slice_balance = balances

    return engine._slice_balance[index]


def explain(engine):
    if engine.finished:
        return (
            f"All processes finished at time "
            f"{engine.total_time}."
        )

    block = engine.current_block()

    if not block:
        return "No execution block selected."

    if block["pid"] == 0:
        return (
            f"The CPU is idle until the next arrival "
            f"at time {block['end']}."
        )

    start = block["start"]

    index = bisect_right(
        engine.block_starts,
        start,
    ) - 1

    previous = engine.timeline[index - 1] if index else None

    jobs = {
        p["pid"]: p
        for p in engine.processes
    }

    job = jobs[block["pid"]]
    name = f"P{job['pid']}"

    old = jobs.get(previous["pid"]) if previous else None

    unfinished = (
        old is not None
        and old["completion"] > start
    )

    prefix = f"At time {start}, "
    algorithm = engine.algorithm

    if algorithm == "FCFS":
        return (
            prefix
            + f"{name} was first in the ready queue. "
            + f"It arrived at time {job['arrival']}."
        )

    if algorithm == "SJF":
        return (
            prefix
            + f"{name} had the shortest available burst "
            + f"of {_units(job['burst'])}."
        )

    if algorithm == "Priority":
        used = job["burst"] - _remaining_at(
            engine, job, start
        )

        waited = start - job["arrival"] - used
        rank = engine.effective_priority(job, waited)

        detail = f"{name} ran with priority {rank}."

        if rank != job["priority"]:
            detail = (
                f"{name} ran with effective priority {rank}. "
                f"It started at priority {job['priority']} "
                f"and waited {_units(waited)}."
            )

        if engine.result.get("priority_mode") == "rr":
            detail += " Equal priorities take turns."

        return prefix + detail

    if algorithm == "SRTN":
        left = _remaining_at(engine, job, start)

        if unfinished:
            other = _remaining_at(engine, old, start)

            return (
                prefix
                + f"{name} interrupted P{old['pid']}. "
                + f"It needed {_units(left)} while "
                + f"P{old['pid']} had {_units(other)} left."
            )

        return (
            prefix
            + f"{name} had the shortest remaining time "
            + f"of {_units(left)}."
        )

    if algorithm == "RR":
        if unfinished:
            left = _remaining_at(engine, old, start)

            if old["pid"] == job["pid"]:
                return (
                    prefix
                    + f"{name} received another turn because "
                    + "no other process was ready."
                )

            return (
                prefix
                + f"P{old['pid']} used its quantum and "
                + f"rejoined the queue with {_units(left)} left. "
                + f"{name} was next."
            )

        return (
            prefix
            + f"{name} was first in line and received "
            + f"up to {_units(engine.result['quantum'])}."
        )

    if algorithm == "MLFQ":
        level = block["queue_level"]

        if unfinished:
            prior = previous["queue_level"]

            left = _slice_left(engine, index - 1)

            if left:
                return (
                    prefix
                    + f"{name} in Q{level} interrupted "
                    + f"P{old['pid']} in Q{prior}. "
                    + f"P{old['pid']} kept {_units(left)} "
                    + "of its turn."
                )

            if prior < len(QUANTA) - 1:
                return (
                    prefix
                    + f"P{old['pid']} used its Q{prior} quantum "
                    + f"and moved to Q{prior + 1}. "
                    + f"{name} now runs in Q{level}."
                )

            return (
                prefix
                + f"P{old['pid']} used its Q{prior} quantum "
                + f"and rejoined Q{prior}. "
                + f"{name} now runs in Q{level}."
            )

        return (
            prefix
            + f"{name} was first in Q{level}, "
            + "the highest nonempty queue."
        )

    return prefix + f"{name} received the CPU."
