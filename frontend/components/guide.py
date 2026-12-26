import flet as ft

from frontend import theme as t
from frontend.components.common import (
    text, heading, caption, divider, panel
)


GUIDE = {
    "FCFS": (
        "Non-preemptive",
        "Processes run in arrival order. Each process finishes "
        "before the next one receives the CPU."
    ),
    "SJF": (
        "Non-preemptive",
        "The available process with the shortest burst time "
        "runs first. Equal burst times are resolved by arrival order."
    ),
    "SRTN": (
        "Preemptive",
        "The process with the shortest remaining execution time "
        "receives the CPU. A shorter arriving process can interrupt "
        "the current process."
    ),
    "Priority": (
        "Configurable",
        "Lower numbers indicate higher priority. In non-preemptive "
        "mode, the running process finishes first. Preemptive mode "
        "allows a higher-priority arrival to interrupt it. "
        "Round Robin shares CPU time among equal priorities. "
        "Aging gradually improves the priority of waiting processes "
        "to reduce starvation."
    ),
    "RR": (
        "Preemptive",
        "Each process receives a fixed time quantum. Unfinished "
        "processes return to the back of the ready queue."
    ),
    "MLFQ": (
        "Preemptive",
        "Processes move through three queues with time quanta "
        "of 2, 4 and 8 units. A process waiting for 10 consecutive "
        "units at a lower level is promoted."
    ),
}


def guide_view():
    rows = []

    for key, (category, description) in GUIDE.items():
        rows.append(
            ft.Container(
                padding=12,
                content=ft.Column(
                    spacing=7,
                    controls=[
                        ft.Row(
                            wrap=True,
                            controls=[
                                text(
                                    key, 15, t.ACCENT, True
                                ),
                                text(
                                    t.ALGORITHM_NAMES[key],
                                    15, t.TEXT, True
                                ),
                                caption(category),
                            ],
                        ),
                        text(
                            description,
                            14,
                            t.SECONDARY,
                        ),
                    ],
                ),
            )
        )

        rows.append(divider())

    formulas = [
        ("Turnaround time", "Completion time − Arrival time"),
        ("Waiting time", "Turnaround time − Burst time"),
        ("Response time", "First start time − Arrival time"),
        ("CPU utilization", "(Busy time / Total time) × 100"),
    ]

    formula_rows = []

    for name, formula in formulas:
        formula_rows.append(
            ft.Column(
                spacing=5,
                controls=[
                    text(name, 14, t.TEXT, True),
                    text(formula, 13, t.ACCENT, mono=True),
                ],
            )
        )

    return ft.Container(
        padding=16,
        content=ft.Column(
            spacing=16,
            horizontal_alignment=ft.CrossAxisAlignment.STRETCH,
            controls=[
                heading("Scheduling algorithms"),
                panel(ft.Column(spacing=4, controls=rows)),
                heading("Performance calculations"),
                panel(
                    ft.Column(
                        spacing=18,
                        controls=formula_rows,
                    )
                ),
            ],
        ),
    )
