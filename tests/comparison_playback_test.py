import unittest

from frontend.backend_client import compare_all
from frontend.comparison_playback import ComparisonPlayback
from frontend.workload import sample_workload


class ComparisonPlaybackTests(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.data = compare_all(
            sample_workload(),
            quantum=2,
        )

    def setUp(self):
        self.engine = ComparisonPlayback(self.data)

    def test_initial_state(self):
        self.assertEqual(self.engine.current_time, 0)
        self.assertEqual(self.engine.total_time, 23)
        self.assertEqual(len(self.engine.engines), 6)
        self.assertFalse(self.engine.playing)

    def test_play(self):
        self.engine.play()
        self.engine.tick()

        self.assertEqual(self.engine.current_time, 1)
        self.assertTrue(self.engine.playing)

    def test_pause(self):
        self.engine.play()
        self.engine.tick()
        self.engine.pause()
        self.engine.tick()

        self.assertEqual(self.engine.current_time, 1)

    def test_synchronized_execution(self):
        for time in range(self.engine.total_time + 1):
            self.engine.seek(time)

            for engine in self.engine.engines.values():
                self.assertEqual(engine.current_time, time)

    def test_step_forward(self):
        self.engine.step_forward()

        self.assertEqual(self.engine.current_time, 1)
        self.assertFalse(self.engine.playing)

    def test_step_backward(self):
        self.engine.seek(10)
        self.engine.step_backward()

        self.assertEqual(self.engine.current_time, 9)

    def test_reset(self):
        self.engine.seek(15)
        self.engine.reset()

        self.assertEqual(self.engine.current_time, 0)

        for engine in self.engine.engines.values():
            self.assertEqual(engine.current_time, 0)

    def test_speed_control(self):
        self.engine.set_speed(2)

        self.assertAlmostEqual(self.engine.delay, 0.3)

        self.engine.set_speed(4)

        self.assertAlmostEqual(self.engine.delay, 0.15)

    def test_timeline_accuracy(self):
        for time in range(24):
            self.engine.seek(time)

            for algorithm in self.engine.engines:
                timeline = self.engine.timeline(algorithm)

                executed = sum(
                    block["end"] - block["start"]
                    for block in timeline
                )

                self.assertEqual(executed, time)

    def test_running_processes(self):
        self.engine.seek(4)

        expected = {
            "FCFS": 1,
            "SJF": 1,
            "SRTN": 2,
            "Priority": 1,
            "RR": 3,
            "MLFQ": 3,
        }

        for algorithm, pid in expected.items():
            self.assertEqual(
                self.engine.running_pid(algorithm),
                pid,
            )

    def test_completion(self):
        self.engine.play()

        for _ in range(23):
            self.engine.tick()

        self.assertTrue(self.engine.finished)
        self.assertFalse(self.engine.playing)
        self.assertEqual(self.engine.progress, 1.0)

        for algorithm in self.engine.engines:
            self.assertEqual(
                self.engine.completed_count(algorithm),
                5,
            )

    def test_best_waiting_time(self):
        self.assertEqual(
            self.engine.best_algorithms("average_waiting"),
            ["SRTN"],
        )

    def test_best_turnaround_time(self):
        self.assertEqual(
            self.engine.best_algorithms("average_turnaround"),
            ["SRTN"],
        )

    def test_best_response_time(self):
        self.assertEqual(
            self.engine.best_algorithms("average_response"),
            ["MLFQ"],
        )

    def test_rankings(self):
        rankings = self.engine.rankings()

        self.assertEqual(rankings[0]["algorithm"], "SRTN")
        self.assertEqual(rankings[0]["rank"], 1)
        self.assertAlmostEqual(rankings[0]["value"], 5.60)

    def test_equal_rankings(self):
        data = compare_all([
            {
                "pid": 1,
                "arrival": 0,
                "burst": 5,
                "priority": 1,
            }
        ])

        engine = ComparisonPlayback(data)

        rankings = engine.rankings()

        self.assertEqual(len(rankings), 6)

        for result in rankings:
            self.assertEqual(result["rank"], 1)


if __name__ == "__main__":
    unittest.main(verbosity=2)
