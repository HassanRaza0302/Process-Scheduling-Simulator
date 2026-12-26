"""Coordinate playback across multiple scheduling results."""

from math import isclose

from frontend.playback import PlaybackEngine


class ComparisonPlayback:

    SPEEDS = PlaybackEngine.SPEEDS

    def __init__(self, comparison):
        results = comparison.get("results", [])

        if not results:
            raise ValueError("No scheduling results available.")

        self.results = results

        self.engines = {
            result["algorithm"]: PlaybackEngine(result)
            for result in results
        }

        if len(self.engines) != len(results):
            raise ValueError("Duplicate scheduling algorithm.")

        self.total_time = max(
            engine.total_time
            for engine in self.engines.values()
        )

        self.current_time = 0
        self.speed = 1.0
        self.playing = False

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
            self.seek(0)

        self.playing = True

    def pause(self):
        self.playing = False

    def reset(self):
        self.playing = False
        self.seek(0)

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

        for engine in self.engines.values():
            engine.seek(self.current_time)

        if self.finished:
            self.playing = False

    def tick(self):
        if self.playing and not self.finished:
            self.seek(self.current_time + 1)

    def step_forward(self):
        self.pause()
        self.seek(self.current_time + 1)

    def step_backward(self):
        self.pause()
        self.seek(self.current_time - 1)

    def timeline(self, algorithm):
        return self.engines[algorithm].visible_timeline()

    def running_pid(self, algorithm):
        return self.engines[algorithm].running_pid()

    def completed_count(self, algorithm):
        engine = self.engines[algorithm]

        return len(engine.completed_processes())

    def utilization(self, algorithm):
        return self.engines[algorithm].cpu_utilization()

    def best_algorithms(self, metric):
        supported = {
            "average_waiting",
            "average_turnaround",
            "average_response",
            "cpu_utilization",
        }

        if metric not in supported:
            raise ValueError("Unknown performance metric.")

        values = [
            result[metric]
            for result in self.results
        ]

        best = (
            max(values)
            if metric == "cpu_utilization"
            else min(values)
        )

        return [
            result["algorithm"]
            for result in self.results
            if isclose(
                result[metric],
                best,
                rel_tol=1e-9,
                abs_tol=1e-9,
            )
        ]

    def rankings(self, metric="average_waiting"):
        supported = {
            "average_waiting",
            "average_turnaround",
            "average_response",
            "cpu_utilization",
        }

        if metric not in supported:
            raise ValueError("Unknown performance metric.")

        ordered = sorted(
            self.results,
            key=lambda result: result[metric],
            reverse=metric == "cpu_utilization",
        )

        rankings = []
        previous = None
        rank = 0

        for index, result in enumerate(ordered, start=1):
            value = result[metric]

            if previous is None or not isclose(
                value,
                previous,
                rel_tol=1e-9,
                abs_tol=1e-9,
            ):
                rank = index

            rankings.append({
                "rank": rank,
                "algorithm": result["algorithm"],
                "value": value,
            })

            previous = value

        return rankings
