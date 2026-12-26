import unittest
from copy import deepcopy

from frontend.backend_client import (
    ALGORITHMS,
    SimulationError,
    run_algorithm,
    compare_all,
)


class IntegrationTests(unittest.TestCase):

    def setUp(self):
        self.processes = [
            {"pid": 1, "arrival": 0, "burst": 5, "priority": 2},
            {"pid": 2, "arrival": 1, "burst": 2, "priority": 3},
            {"pid": 3, "arrival": 2, "burst": 1, "priority": 1},
        ]

    def check_algorithm(self, algorithm, waiting):
        result = run_algorithm(
            algorithm, self.processes, quantum=2
        )

        self.assertEqual(result["algorithm"], algorithm)
        self.assertEqual(result["total_time"], 8)
        self.assertEqual(result["idle_time"], 0)
        self.assertEqual(len(result["processes"]), 3)

        self.assertAlmostEqual(
            result["average_waiting"], waiting, places=5
        )

        self.assertAlmostEqual(
            result["cpu_utilization"], 100.0, places=5
        )

        for process in result["processes"]:
            self.assertEqual(process["state"], "Terminated")
            self.assertEqual(process["remaining"], 0)

        executed = sum(
            block["end"] - block["start"]
            for block in result["timeline"]
            if block["pid"] != 0
        )

        self.assertEqual(executed, 8)

    def test_fcfs(self):
        self.check_algorithm("FCFS", 3.0)

    def test_sjf(self):
        self.check_algorithm("SJF", 8 / 3)

    def test_srtn(self):
        self.check_algorithm("SRTN", 4 / 3)

    def test_priority(self):
        self.check_algorithm("Priority", 8 / 3)

    def test_round_robin(self):
        self.check_algorithm("RR", 2.0)

    def test_mlfq(self):
        self.check_algorithm("MLFQ", 2.0)

    def test_comparison(self):
        data = compare_all(self.processes, quantum=2)

        self.assertEqual(len(data["results"]), 6)
        self.assertEqual(data["winners"], ["SRTN"])

        self.assertAlmostEqual(
            data["lowest_average_waiting"],
            4 / 3,
            places=5
        )

        names = {
            result["algorithm"]
            for result in data["results"]
        }

        self.assertEqual(names, set(ALGORITHMS))

    def test_invalid_algorithm(self):
        with self.assertRaises(SimulationError):
            run_algorithm("UNKNOWN", self.processes)

    def test_duplicate_pid(self):
        self.processes[1]["pid"] = 1

        with self.assertRaises(SimulationError):
            compare_all(self.processes)

    def test_empty_workload(self):
        with self.assertRaises(SimulationError):
            compare_all([])

    def test_invalid_quantum(self):
        with self.assertRaises(SimulationError):
            run_algorithm("RR", self.processes, quantum=0)

    def test_negative_burst(self):
        self.processes[0]["burst"] = -5

        with self.assertRaises(SimulationError):
            run_algorithm("FCFS", self.processes)

    def test_large_workload(self):
        processes = [
            {
                "pid": i + 1,
                "arrival": 0,
                "burst": 5,
                "priority": i % 5,
            }
            for i in range(100)
        ]

        data = compare_all(processes, quantum=1)

        self.assertEqual(len(data["results"]), 6)

        for result in data["results"]:
            self.assertEqual(len(result["processes"]), 100)
            self.assertEqual(result["total_time"], 500)
            self.assertEqual(result["idle_time"], 0)

    def test_repeated_execution(self):
        original = compare_all(self.processes, quantum=2)

        for _ in range(10):
            current = compare_all(self.processes, quantum=2)

            self.assertEqual(
                current["results"],
                original["results"]
            )

    def test_tied_winners(self):
        processes = [
            {"pid": 1, "arrival": 0, "burst": 5, "priority": 1}
        ]

        data = compare_all(processes)

        self.assertEqual(set(data["winners"]), set(ALGORITHMS))
        self.assertEqual(data["lowest_average_waiting"], 0)

    def test_idle_time(self):
        processes = [
            {"pid": 1, "arrival": 3, "burst": 2, "priority": 1}
        ]

        result = run_algorithm("FCFS", processes)

        self.assertEqual(result["idle_time"], 3)
        self.assertEqual(result["total_time"], 5)
        self.assertEqual(result["timeline"][0]["pid"], 0)

        self.assertAlmostEqual(
            result["cpu_utilization"], 40.0, places=5
        )

    def test_mlfq_transitions(self):
        processes = [
            {"pid": 1, "arrival": 0, "burst": 9, "priority": 1}
        ]

        result = run_algorithm("MLFQ", processes)

        levels = [
            block["queue_level"]
            for block in result["timeline"]
        ]

        self.assertEqual(levels, [0, 1, 2])

    def test_input_preservation(self):
        original = deepcopy(self.processes)

        compare_all(self.processes)

        self.assertEqual(self.processes, original)


if __name__ == "__main__":
    unittest.main(verbosity=2)
