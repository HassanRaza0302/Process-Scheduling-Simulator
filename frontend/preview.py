import flet as ft

from frontend import theme as t
from frontend.backend_client import compare_all, SimulationError


SAMPLE = [
    {"pid": 1, "arrival": 0, "burst": 8, "priority": 3},
    {"pid": 2, "arrival": 1, "burst": 4, "priority": 1},
    {"pid": 3, "arrival": 2, "burst": 6, "priority": 4},
    {"pid": 4, "arrival": 3, "burst": 2, "priority": 2},
    {"pid": 5, "arrival": 4, "burst": 3, "priority": 0},
]


def text(value, size=14, color=t.TEXT,
         bold=False, mono=False):
    return ft.Text(
        str(value),
        size=size,
        color=color,
        font_family=t.MONO if mono else None,
        weight=(
            ft.FontWeight.BOLD
            if bold
            else ft.FontWeight.NORMAL
        ),
    )


def divider():
    return ft.Container(
        height=1,
        bgcolor=t.DIVIDER,
    )


def main(page: ft.Page):
    page.title = "Process Scheduling Simulator"
    page.bgcolor = t.BACKGROUND
    page.theme_mode = ft.ThemeMode.DARK
    page.padding = 0
    page.spacing = 0
    page.scroll = ft.ScrollMode.AUTO

    try:
        data = compare_all(SAMPLE, quantum=2)
    except SimulationError as error:
        page.add(
            ft.Container(
                padding=30,
                content=text(str(error), 15, t.ERROR),
            )
        )
        return

    results = data["results"]
    winners = data["winners"]
    total_time = max(r["total_time"] for r in results)

    selected_pid = None
    selected_detail = (
        "Select a block to view execution details."
    )

    root = ft.Column(
        spacing=0,
        horizontal_alignment=ft.CrossAxisAlignment.STRETCH,
    )
    page.add(root)

    def build():
        nonlocal selected_pid, selected_detail

        available = page.width or 1450

        name_width = 100
        metric_width = 110
        gap = 12

        chart_width = max(
            600,
            int(available - 100 - name_width
                - 3 * metric_width - 4 * gap)
        )

        unit = chart_width / total_time

        def inspect(algorithm, block):
            nonlocal selected_pid, selected_detail

            pid = block["pid"]
            start = block["start"]
            end = block["end"]
            level = block["queue_level"]

            selected_pid = pid

            process_name = f"P{pid}" if pid else "Idle"

            selected_detail = (
                f"{algorithm}     /     {process_name}"
                f"     /     Start {start}"
                f"     /     End {end}"
                f"     /     Duration {end - start}"
            )

            if level >= 0:
                selected_detail += f"     /     Queue {level}"

            build()

        def select_process(pid):
            nonlocal selected_pid, selected_detail

            if selected_pid == pid:
                selected_pid = None
                selected_detail = (
                    "Select a block to view execution details."
                )
            else:
                selected_pid = pid
                process = next(
                    p for p in SAMPLE if p["pid"] == pid
                )

                selected_detail = (
                    f"P{pid}"
                    f"     /     Arrival {process['arrival']}"
                    f"     /     Burst {process['burst']}"
                    f"     /     Priority {process['priority']}"
                )

            build()

        def clear_selection(e):
            nonlocal selected_pid, selected_detail

            selected_pid = None
            selected_detail = (
                "Select a block to view execution details."
            )

            build()

        def legend_item(process):
            pid = process["pid"]

            active = selected_pid is None or selected_pid == pid

            return ft.Container(
                width=135,
                padding=5,
                border_radius=4,
                bgcolor=(
                    t.SURFACE
                    if selected_pid == pid
                    else t.WORKSPACE
                ),
                on_click=lambda e, key=pid: select_process(key),
                content=ft.Row(
                    tight=True,
                    spacing=8,
                    controls=[
                        ft.Container(
                            width=11,
                            height=11,
                            border_radius=2,
                            bgcolor=t.process_color(pid),
                        ),
                        text(
                            f"P{pid}",
                            13,
                            t.TEXT if active else t.MUTED,
                            True,
                            True,
                        ),
                        text(
                            f'{process["burst"]} units',
                            12,
                            t.SECONDARY,
                        ),
                    ],
                ),
            )

        def ruler():
            marks = []

            major_step = 2

            if unit < 22:
                major_step = 5

            if unit < 10:
                major_step = 10

            for tick in range(total_time + 1):
                position = tick * unit
                major = tick % major_step == 0
                endpoint = tick == total_time

                marks.append(
                    ft.Container(
                        left=min(position, chart_width - 1),
                        bottom=0,
                        width=1,
                        height=9 if major or endpoint else 4,
                        bgcolor=(
                            t.MUTED
                            if major or endpoint
                            else t.BORDER
                        ),
                    )
                )

                if not major and not endpoint:
                    continue

                if (
                    not endpoint
                    and tick != 0
                    and total_time - tick < major_step
                ):
                    continue

                label_width = 36

                left = max(
                    0,
                    min(
                        position - label_width / 2,
                        chart_width - label_width,
                    ),
                )

                alignment = ft.Alignment.CENTER

                if tick == 0:
                    alignment = ft.Alignment.CENTER_LEFT

                if endpoint:
                    alignment = ft.Alignment.CENTER_RIGHT

                marks.append(
                    ft.Container(
                        left=left,
                        top=0,
                        width=label_width,
                        alignment=alignment,
                        content=text(
                            tick,
                            12,
                            t.TEXT if endpoint else t.SECONDARY,
                            mono=True,
                        ),
                    )
                )

            marks.append(
                ft.Container(
                    bottom=0,
                    left=0,
                    right=0,
                    height=1,
                    bgcolor=t.BORDER,
                )
            )

            return ft.Stack(
                width=chart_width,
                height=30,
                controls=marks,
            )

        def timeline(result):
            blocks = []

            for block in result["timeline"]:
                pid = block["pid"]
                start = block["start"]
                end = block["end"]
                duration = end - start

                width = duration * unit

                active = (
                    selected_pid is None or selected_pid == pid
                )

                color = (
                    t.process_color(pid)
                    if active
                    else "#38434F"
                )

                foreground = (
                    "#111820"
                    if active and pid != 0
                    else t.SECONDARY
                )

                caption = f"P{pid}" if pid else "Idle"

                blocks.append(
                    ft.Container(
                        left=start * unit,
                        top=0,
                        width=max(1, width - 1),
                        height=34,
                        bgcolor=color,
                        border_radius=2,
                        alignment=ft.Alignment.CENTER,
                        content=(
                            text(
                                caption,
                                12,
                                foreground,
                                True,
                                True,
                            )
                            if width >= 25 else None
                        ),
                        on_click=lambda e,
                        a=result["algorithm"],
                        b=block: inspect(a, b),
                    )
                )

            return ft.Stack(
                controls=blocks,
                width=chart_width,
                height=34,
            )

        def metric(value, highlight=False):
            return ft.Container(
                width=metric_width,
                alignment=ft.Alignment.CENTER_RIGHT,
                content=text(
                    f"{value:.2f}",
                    14,
                    t.ACCENT if highlight else t.TEXT,
                    highlight,
                    True,
                ),
            )

        def heading(value):
            return ft.Container(
                width=metric_width,
                alignment=ft.Alignment.CENTER_RIGHT,
                content=text(value, 12, t.SECONDARY),
            )

        def algorithm_row(result):
            name = result["algorithm"]
            winner = name in winners

            return ft.Row(
                spacing=gap,
                controls=[
                    ft.Container(
                        width=name_width,
                        content=ft.Row(
                            spacing=8,
                            controls=[
                                ft.Container(
                                    width=3,
                                    height=19,
                                    bgcolor=(
                                        t.ACCENT
                                        if winner
                                        else t.WORKSPACE
                                    ),
                                ),
                                text(
                                    name,
                                    14,
                                    t.ACCENT if winner else t.TEXT,
                                    True,
                                ),
                            ],
                        ),
                    ),
                    timeline(result),
                    metric(result["average_waiting"], winner),
                    metric(result["average_turnaround"]),
                    metric(result["average_response"]),
                ],
            )

        toolbar = ft.Container(
            bgcolor=t.WORKSPACE,
            padding=11,
            content=ft.Row(
                spacing=12,
                wrap=True,
                controls=[
                    ft.Icon(
                        ft.Icons.MEMORY,
                        color=t.ACCENT,
                        size=24,
                    ),
                    text(
                        "Process Scheduling Simulator",
                        18,
                        t.TEXT,
                        True,
                    ),
                    text("/", 17, t.MUTED),
                    text(
                        "Algorithm comparison",
                        14,
                        t.SECONDARY,
                    ),
                ],
            ),
        )

        introduction = ft.Row(
            spacing=20,
            wrap=True,
            controls=[
                text("Execution timeline", 19, t.TEXT, True),
                text(f"{len(SAMPLE)} processes", 13, t.SECONDARY),
                text(
                    f"{total_time} time units",
                    13,
                    t.SECONDARY,
                ),
                text("RR quantum 2", 13, t.SECONDARY),
            ],
        )

        legend = ft.Row(
            spacing=10,
            scroll=ft.ScrollMode.AUTO,
            controls=[legend_item(p) for p in SAMPLE],
        )

        table_header = ft.Row(
            spacing=gap,
            controls=[
                ft.Container(
                    width=name_width,
                    content=text(
                        "Algorithm", 12, t.SECONDARY
                    ),
                ),
                ruler(),
                heading("Avg. waiting"),
                heading("Avg. turnaround"),
                heading("Avg. response"),
            ],
        )

        table = ft.Column(
            spacing=10,
            controls=[
                table_header,
                *[algorithm_row(r) for r in results],
            ],
        )

        table_scroll = ft.Row(
            controls=[table],
            scroll=ft.ScrollMode.AUTO,
        )

        inspection = ft.Row(
            spacing=20,
            wrap=True,
            controls=[
                text(
                    selected_detail,
                    13,
                    t.TEXT if selected_pid is not None
                    else t.SECONDARY,
                    mono=True,
                ),
                ft.Container(
                    on_click=clear_selection,
                    padding=6,
                    content=text(
                        "Clear selection",
                        13,
                        t.ACCENT,
                    ),
                ),
            ],
        )

        workspace = ft.Container(
            bgcolor=t.WORKSPACE,
            padding=14,
            border_radius=t.PANEL_RADIUS,
            content=ft.Column(
                spacing=10,
                controls=[
                    legend,
                    divider(),
                    table_scroll,
                    divider(),
                    inspection,
                ],
            ),
        )

        summary = ft.Row(
            spacing=10,
            wrap=True,
            controls=[
                text(
                    "Lowest average waiting time",
                    14,
                    t.SECONDARY,
                ),
                text(
                    ", ".join(winners),
                    15,
                    t.ACCENT,
                    True,
                ),
                text(
                    f'{data["lowest_average_waiting"]:.2f} time units',
                    14,
                    t.TEXT,
                    mono=True,
                ),
            ],
        )

        body = ft.Container(
            padding=16,
            content=ft.Column(
                spacing=11,
                controls=[
                    introduction,
                    workspace,
                    summary,
                ],
            ),
        )

        root.controls = [
            toolbar,
            divider(),
            body,
        ]

        page.update()

    page.on_resize = lambda e: build()

    build()


if __name__ == "__main__":
    ft.run(main)
