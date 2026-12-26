# Process Scheduling Simulator

An interactive desktop application for studying CPU scheduling in operating systems. Enter a set of processes, run a scheduling algorithm and follow each execution decision on a Gantt chart.

The simulator supports six scheduling algorithms. A comparison screen runs the same workload through all six and displays their execution timelines and performance measurements together.

The scheduling engine is written in C. The desktop interface uses Python and Flet.

![Process Scheduling Simulator](docs/screenshots/simulator.png)

## Project Information

| Detail | Information |
|---|---|
| Course | Operating Systems |
| Project type | Software development |
| Platform | Linux |
| Group members | 2 |

## Features

- Add, edit and remove processes.
- Specify arrival time, burst time and priority for each process.
- Run six CPU scheduling algorithms.
- Configure the Round Robin time quantum.
- Switch between three Priority Scheduling modes.
- Enable priority aging and adjust its interval.
- Follow CPU execution through animated Gantt charts.
- Inspect the ready queue and individual process states.
- Pause, resume, restart and step through execution.
- Adjust playback speed and seek to a specific time.
- Observe process movement between MLFQ queues.
- Compare execution timelines and performance measurements.
- Read scheduling explanations during playback.
- Review scheduling rules in the built-in Algorithm Guide.

## Scheduling Algorithms

| Algorithm | Scheduling rule | Preemption |
|---|---|---|
| FCFS | Runs processes in arrival order | No |
| SJF | Selects the available process with the shortest burst | No |
| SRTN | Selects the process with the shortest remaining execution time | Yes |
| Priority | Selects the available process with the highest priority | Configurable |
| Round Robin | Gives each ready process a fixed time quantum | Yes |
| MLFQ | Moves processes between three scheduling queues | Yes |

### First Come First Served

Processes receive the CPU in arrival order. Once a process starts, it continues until completion.

A long process can increase the waiting time of shorter processes behind it.

### Shortest Job First

The scheduler selects the shortest burst among processes that have already arrived. The selected process runs until completion.

### Shortest Remaining Time Next

The scheduler considers the remaining execution time of each available process. A newly arrived process can interrupt the running process if it needs less CPU time.

### Priority Scheduling

A lower numerical value represents a higher priority. Priority 0 is the highest supported priority.

The simulator provides three modes.

| Mode | Behaviour |
|---|---|
| Non-preemptive | The running process finishes before the next selection |
| Preemptive | A higher-priority arrival can interrupt the running process |
| Round Robin | Processes with equal priority share CPU time using a configurable quantum |

![Priority Scheduling with aging enabled](docs/screenshots/priority.png)

#### Aging

A process with low priority may wait for a long time while higher-priority processes continue to receive CPU time.

Aging reduces this problem by improving a process's effective priority as its accumulated waiting time increases.

```text
Effective priority = max(0, original priority - floor(waiting time / aging interval))
```

For example, a process with an original priority of 3 and an aging interval of 5 receives the following effective priorities.

| Accumulated waiting time | Effective priority |
|---:|---:|
| 0 | 3 |
| 5 | 2 |
| 10 | 1 |
| 15 | 0 |

The original priority remains available for reference.

### Round Robin

Each process receives a fixed amount of CPU time. If it still needs execution time when its quantum expires, it returns to the ready queue.

The time quantum can be changed before starting a simulation.

### Multilevel Feedback Queue

MLFQ uses three queues with different time quanta.

| Queue | Priority level | Time quantum |
|---|---|---:|
| Q0 | High | 2 |
| Q1 | Medium | 4 |
| Q2 | Low | 8 |

New processes enter Q0. A process that uses its full quantum without finishing moves to a lower queue when one is available.

Higher-priority queues receive CPU time first. A process waiting for 10 consecutive time units in a lower queue is promoted.

The interface displays each queue separately during execution.

![Multilevel Feedback Queue visualization](docs/screenshots/mlfq.png)

## Application Screens

### Simulator

The simulator contains the process list, scheduling settings, execution timeline and playback controls.

During playback, the process monitor displays:

- Current process state
- Original burst time
- Executed CPU time
- Remaining CPU time
- Accumulated waiting time
- Completion progress

The application also displays CPU utilization and the number of running, ready and completed processes.

### Comparison

The comparison screen displays all six algorithms against the same workload and time scale.

Each process keeps its assigned colour across the charts. Users can inspect execution blocks, replay the schedules together and compare their performance.

The screen identifies the lowest average waiting, turnaround and response times for the selected workload.

![Comparison of six scheduling algorithms](docs/screenshots/comparison.png)

### Algorithm Guide

The guide explains scheduling rules, preemption, priority aging and performance calculations.

## System Architecture

The application separates scheduling calculations from graphical presentation.

| Component | Responsibility |
|---|---|
| C scheduling engine | Scheduling decisions, execution timelines and process metrics |
| Python frontend | User input, application state and result presentation |
| Flet | Desktop interface and graphical controls |
| Unix domain sockets | Communication between the frontend and backend |
| JSON | Structured requests and responses |
| POSIX threads | Concurrent scheduling calculations in comparison mode |
| Mutexes | Synchronization of shared operations |

### Execution flow

1. The user enters process details and selects a scheduling algorithm.
2. The Python frontend prepares a JSON request.
3. The frontend starts the compiled C backend and communicates through a Unix domain socket pair.
4. The backend validates the request and calculates the execution schedule.
5. The backend returns the execution timeline and performance results.
6. Python reconstructs the process states at each playback position.
7. The interface displays the timeline, ready queue and process measurements.

The Gantt chart represents simulated CPU time. Changing playback speed affects how quickly the results appear on screen. It does not change scheduling calculations.

## Requirements

The application was developed and tested on Ubuntu running inside VMware.

| Software | Development environment |
|---|---|
| Ubuntu | 26.04 LTS |
| Architecture | x86_64 |
| Python | 3.14.4 |
| Flet | 1.2.0 |
| GCC | 15.2.0 |
| GNU Make | 4.4.1 |
| json-c | 0.18 |
| Valgrind | 3.26.0 |

A graphical Linux desktop session is required to run the desktop interface.

## Installation

### 1. Install system dependencies

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    git \
    python3 \
    python3-pip \
    python3-venv \
    pkg-config \
    libjson-c-dev \
    valgrind
```

### 2. Clone the repository

```bash
git clone https://github.com/HassanRaza0302/Process-Scheduling-Simulator.git
cd Process-Scheduling-Simulator
```

### 3. Create a Python virtual environment

```bash
python3 -m venv .venv
source .venv/bin/activate
```

### 4. Install Python dependencies

```bash
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

### 5. Compile the scheduling engine

```bash
make
```

The compiled scheduler is located at:

```text
build/engine/scheduler
```

### 6. Launch the application

```bash
python -m frontend.main
```

The frontend starts the scheduling backend automatically when a simulation is requested.

## Running the Application Again

From the project directory, activate the virtual environment and launch the application.

```bash
source .venv/bin/activate
python -m frontend.main
```

Run `make` again after changing the C source files.

## Example Workload

The following workload demonstrates differences between the scheduling algorithms.

| PID | Arrival time | Burst time | Priority |
|---|---:|---:|---:|
| P1 | 0 | 8 | 3 |
| P2 | 1 | 4 | 1 |
| P3 | 2 | 6 | 4 |
| P4 | 3 | 2 | 2 |
| P5 | 4 | 3 | 0 |

Use the following settings to reproduce the comparison.

| Setting | Value |
|---|---|
| Round Robin quantum | 2 |
| Priority mode | Non-preemptive |
| Priority aging | Disabled |
| Total CPU burst time | 23 units |

### Comparison results

| Algorithm | Avg. waiting | Avg. turnaround | Avg. response |
|---|---:|---:|---:|
| FCFS | 9.60 | 14.20 | 9.60 |
| SJF | 7.60 | 12.20 | 7.60 |
| SRTN | **5.60** | **10.20** | 2.60 |
| Priority | 8.20 | 12.80 | 8.20 |
| Round Robin | 10.80 | 15.40 | 2.80 |
| MLFQ | 10.80 | 15.40 | **2.00** |

SRTN produces the lowest average waiting and turnaround times for this workload. MLFQ gives the lowest average response time.

Changing the arrival times, burst lengths, priorities or quantum can change these results.

## Worked Priority Scheduling Example

Consider five processes arriving at time 0.

| PID | Burst time | Priority |
|---|---:|---:|
| P1 | 10 | 3 |
| P2 | 1 | 1 |
| P3 | 2 | 4 |
| P4 | 1 | 5 |
| P5 | 5 | 2 |

With non-preemptive Priority Scheduling and aging disabled, the execution order is P2, P5, P1, P3 and P4.

| Process | Start | Completion | Waiting time |
|---|---:|---:|---:|
| P2 | 0 | 1 | 0 |
| P5 | 1 | 6 | 1 |
| P1 | 6 | 16 | 6 |
| P3 | 16 | 18 | 16 |
| P4 | 18 | 19 | 18 |

```text
Average waiting time = (0 + 1 + 6 + 16 + 18) / 5
                     = 8.2 time units

Average turnaround time = (1 + 6 + 16 + 18 + 19) / 5
                        = 12.0 time units
```

## Performance Measurements

| Measurement | Calculation |
|---|---|
| Completion time | Time at which a process finishes |
| Turnaround time | Completion time minus arrival time |
| Waiting time | Turnaround time minus burst time |
| Response time | First execution time minus arrival time |
| Average waiting time | Total waiting time divided by process count |
| Average turnaround time | Total turnaround time divided by process count |
| Average response time | Total response time divided by process count |
| CPU utilization | Busy CPU time divided by elapsed time, multiplied by 100 |

All scheduling measurements use simulated time units.

## Project Structure

| Path | Contents |
|---|---|
| `backend/include/` | C header files and shared declarations |
| `backend/src/` | Scheduling algorithms, process management and communication |
| `frontend/main.py` | Application entry point and navigation |
| `frontend/backend_client.py` | Communication with the scheduling engine |
| `frontend/playback.py` | Playback state and process reconstruction |
| `frontend/decisions.py` | Scheduling decision explanations |
| `frontend/mlfq_history.py` | MLFQ execution history |
| `frontend/workload.py` | Sample workload and process data |
| `frontend/components/` | Interface components and visualizations |
| `tests/` | Backend and application tests |
| `Makefile` | Compilation and testing commands |
| `requirements.txt` | Python dependencies |

## Testing

### Backend and integration tests

```bash
make clean
make check
```

### Comparison playback tests

```bash
python -m unittest discover -s tests \
    -p "comparison_playback_test.py" -v
```

### Python dependency and syntax checks

```bash
python -m pip check
python -m compileall -q frontend tests
```

### Memory testing

Compile the regular backend test executables before running Valgrind.

```bash
make

for test in build/engine/*_test; do
    echo "Testing $test"

    valgrind \
        --leak-check=full \
        --show-leak-kinds=all \
        --track-origins=yes \
        --error-exitcode=1 \
        "$test" || break
done
```

Run sanitizer-enabled executables separately from Valgrind.

### Test coverage

The project was checked using scheduling examples and application-level tests covering:

- Process input validation
- Different arrival and burst times
- CPU idle intervals
- Scheduling order and preemption
- Round Robin queue rotation
- Priority scheduling modes
- Aging interval boundaries
- MLFQ demotion, interruption and promotion
- JSON request and response handling
- Frontend and backend communication
- Comparison playback reconstruction
- Forward and backward seeking
- Effective priority calculations
- Memory allocation and cleanup

## Project Scope

The simulator models a single CPU executing a finite collection of processes.

Its scheduling decisions use the supplied CPU burst times. The current model does not include disk operations, I/O blocking, multiple CPU cores or context-switch overhead.

The application simulates scheduling decisions for educational use. It does not modify the Linux kernel scheduler or control actual operating system processes.

## Group Members

| Registration number | Name | Primary responsibilities |
|---|---|---|
| 233541 | Hassan Raza | C scheduling engine, process management, scheduling algorithms, threading, synchronization and backend communication |
| 243526 | Abdul Fatir | Python and Flet interface, process editor, Gantt charts, playback controls, process monitoring and frontend integration |

Both members share responsibility for testing, debugging, documentation and the final demonstration.
