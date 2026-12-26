import flet as ft

from frontend import theme as t
from frontend.backend_client import (
    run_algorithm,
    SimulationError,
)

from frontend.components.common import (
    text,
    heading,
    caption,
    divider,
    panel,
    process_label,
    action_button,
    metric,
)


def simulator_view(page, processes, settings):
    root = ft.Column(spacing=0)

    selected = settings.get("algorithm", "FCFS")
    result = None

    quantum = ft.TextField(
        label="Quantum",
        value=str(settings.get("quantum", 2)),
        width=110,
        height=46,
        text_size=14,
        color=t.TEXT,
        border_color=t.BORDER,
        focused_border_color=t.ACCENT,
        bgcolor=t.SURFACE,
        visible=selected == "RR",
    )

    message = text("", 13, t.ERROR)

    def choose_algorithm(key):
        nonlocal selected, result

        selected = key
        settings["algorithm"] = key

        quantum.visible = key == "RR"
        result = None
        message.value = ""

        build()
        page.update()

    def execute(e):
        nonlocal result

        try:
            q = settings.get("quantum", 2)

            if selected == "RR":
                q = int(quantum.value)

                if q <= 0:
                    raise ValueError

                settings["quantum"] = q

            result = run_algorithm(
                selected,
                processes,
                quantum=q,
            )

            message.value = ""

        except (ValueError, TypeError):
            result = None
            message.value = "Enter a positive integer for the quantum."

        except SimulationError as error:
            result = None
            message.value = str(error)

        build()
        page.update()

    def reset(e):
        nonlocal result

        result = None
        message.value = ""

        build()
        page.update()

    def algorithm_button(key):

        active = selected == key

        return ft.Container(
            padding=10,
            border_radius=4,
            bgcolor=t.ACCENT_DARK if active else t.SURFACE,
            on_click=lambda e: choose_algorithm(key),
            content=text(
                key,
                13,
                t.ACCENT if active else t.SECONDARY,
                bold=active,
            ),
        )

    def process_table():
        rows = []

        def cell(value, width=80, header=False):
            return ft.Container(
                width=width,
                alignment=ft.Alignment.CENTER_RIGHT,
                content=text(
                    value,
                    12 if header else 14,
                    t.SECONDARY if header else t.TEXT,
                    mono=not header,
                ),
            )

        rows.append(
            ft.Row(
                spacing=10,
                controls=[
                    ft.Container(
                        width=75,
                        content=caption("Process"),
                    ),
                    cell("Arrival", 65, True),
                    cell("Burst", 60, True),
                    cell("Priority", 65, True),
                ],
            )
        )

        rows.append(divider())

        for p in processes:
            rows.append(
                ft.Row(
                    spacing=10,
                    controls=[
                        ft.Container(
                            width=75,
                            content=process_label(p["pid"]),
                        ),
                        cell(p["arrival"], 65),
                        cell(p["burst"], 60),
                        cell(p["priority"], 65),
                    ],
                )
            )

        return ft.Column(
            spacing=13,
            controls=rows,
            scroll=ft.ScrollMode.AUTO,
            height=220,
        )

    def timeline():
        if result is None:
            return ft.Container(
                height=112,
                bgcolor=t.BACKGROUND,
                border_radius=4,
                alignment=ft.Alignment.CENTER,
                content=text(
                    "Run the simulation to view CPU execution.",
                    14,
                    t.SECONDARY,
                ),
            )

        available = page.width or 1450

        width = max(560, int(available - 520))
        unit = width / result["total_time"]

        blocks = []
        ruler = []

        for block in result["timeline"]:
            pid = block["pid"]
            start = block["start"]
            end = block["end"]

            block_width = (end - start) * unit

            blocks.append(
                ft.Container(
                    left=start * unit,
                    top=0,
                    width=max(1, block_width - 1),
                    height=55,
                    border_radius=2,
                    bgcolor=t.process_color(pid),
                    alignment=ft.Alignment.CENTER,
                    content=(
                        text(
                            f"P{pid}" if pid else "Idle",
                            13,
                            "#111820" if pid else t.TEXT,
                            True,
                            True,
                        )
                        if block_width >= 30 else None
                    ),
                )
            )

        total = result["total_time"]

        step = max(1, (total + 11) // 12)

        for tick in range(0, total, step):
            if tick != 0 and total - tick < step:
                continue

            ruler.append(
                ft.Container(
                    left=max(0, tick * unit - 4),
                    top=0,
                    content=text(
                        tick, 12, t.SECONDARY, mono=True
                    ),
                )
            )

        ruler.append(
            ft.Container(
                right=0,
                top=0,
                content=text(
                    total, 12, t.TEXT, mono=True
                ),
            )
        )

        return ft.Row(
            scroll=ft.ScrollMode.AUTO,
            controls=[
                ft.Column(
                    spacing=7,
                    controls=[
                        ft.Stack(
                            width=width,
                            height=55,
                            controls=blocks,
                        ),
                        ft.Stack(
                            width=width,
                            height=23,
                            controls=ruler,
                        ),
                    ],
                ),
            ],
        )

    def statistics():
        values = [
            ("Avg. waiting", "average_waiting"),
            ("Avg. turnaround", "average_turnaround"),
            ("Avg. response", "average_response"),
            ("CPU utilization", "cpu_utilization"),
        ]

        controls = []

        for title, key in values:
            value = "--"

            if result is not None:
                value = f"{result[key]:.2f}"

                if key == "cpu_utilization":
                    value += "%"

            controls.append(
                metric(
                    title,
                    value,
                    t.ACCENT if key == "average_waiting"
                    else t.TEXT,
                )
            )

        return ft.Row(
            controls=controls,
            spacing=25,
            wrap=True,
            alignment=ft.MainAxisAlignment.SPACE_BETWEEN,
        )

    def result_table():
        if result is None:
            return caption(
                "Process timings will appear after execution."
            )

        columns = [
            ("Process", "pid"),
            ("Start", "start"),
            ("Completion", "completion"),
            ("Turnaround", "turnaround"),
            ("Waiting", "waiting"),
            ("Response", "response"),
        ]

        rows = [
            ft.Row(
                controls=[
                    ft.Container(
                        expand=True,
                        content=caption(title),
                    )
                    for title, key in columns
                ]
            ),
            divider(),
        ]

        for p in result["processes"]:
            cells = []

            for title, key in columns:
                content = (
                    process_label(p["pid"])
                    if key == "pid"
                    else text(p[key], 13, mono=True)
                )

                cells.append(
                    ft.Container(
                        expand=True,
                        content=content,
                    )
                )

            rows.append(ft.Row(controls=cells))

        return ft.Column(
            controls=rows,
            spacing=9,
            scroll=ft.ScrollMode.AUTO,
            height=175,
        )

    def build():
        algorithm_selector = ft.Row(
            spacing=7,
            wrap=True,
            controls=[
                algorithm_button(key)
                for key in t.ALGORITHM_NAMES
            ],
        )

        process_panel = panel(
            ft.Column(
                spacing=15,
                controls=[
                    heading("Processes"),
                    caption(
                        f"{len(processes)} processes in workload"
                    ),
                    divider(),
                    process_table(),
                    divider(),
                    caption("Scheduling algorithm"),
                    algorithm_selector,
                    quantum,
                    ft.Row(
                        spacing=10,
                        controls=[
                            action_button(
                                "Run simulation",
                                ft.Icons.PLAY_ARROW,
                                execute,
                                primary=True,
                            ),
                            action_button(
                                "Reset",
                                ft.Icons.RESTART_ALT,
                                reset,
                            ),
                        ],
                    ),
                    message,
                ],
            )
        )

        execution_panel = panel(
            ft.Column(
                spacing=15,
                controls=[
                    heading(t.ALGORITHM_NAMES[selected]),
                    caption("CPU execution timeline"),
                    timeline(),
                    divider(),
                    statistics(),
                    divider(),
                    heading("Process timings"),
                    result_table(),
                ],
            )
        )

        if (page.width or 1450) >= 1050:
            workspace = ft.Row(
                spacing=16,
                vertical_alignment=ft.CrossAxisAlignment.START,
                controls=[
                    ft.Container(
                        width=365,
                        content=process_panel,
                    ),
                    ft.Container(
                        expand=True,
                        content=execution_panel,
                    ),
                ],
            )
        else:
            workspace = ft.Column(
                spacing=16,
                horizontal_alignment=ft.CrossAxisAlignment.STRETCH,
                controls=[
                    process_panel,
                    execution_panel,
                ],
            )

        root.controls = [
            ft.Container(
                padding=16,
                content=workspace,
            )
        ]

    def resize(e):
        build()
        page.update()

    page.on_resize = resize

    build()

    return root
