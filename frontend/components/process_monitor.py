import flet as ft

from frontend import theme as t
from frontend.components.common import (
    text,
    caption,
    divider,
    process_label,
    state_label,
)


def process_monitor(engine):
    processes = engine.process_snapshot()

    def header_cell(title, expand=1):
        return ft.Container(
            expand=expand,
            alignment=ft.Alignment.CENTER_LEFT,
            content=caption(title),
        )

    def number_cell(value, color=t.TEXT):
        return ft.Container(
            expand=1,
            alignment=ft.Alignment.CENTER_LEFT,
            content=text(
                value,
                13,
                color,
                mono=True,
            ),
        )

    def progress_cell(process):
        progress = max(
            0.0,
            min(1.0, process["progress"])
        )

        pid = process["pid"]

        return ft.Container(
            expand=2,
            content=ft.Row(
                spacing=8,
                controls=[
                    ft.ProgressBar(
                        expand=True,
                        value=progress,
                        height=6,
                        color=t.process_color(pid),
                        bgcolor=t.BORDER,
                    ),
                    ft.Container(
                        width=48,
                        alignment=ft.Alignment.CENTER_RIGHT,
                        content=text(
                            f"{progress * 100:.0f}%",
                            12,
                            t.SECONDARY,
                            mono=True,
                        ),
                    ),
                ],
            ),
        )

    def process_row(process):
        running = process["state"] == "Running"
        completed = process["state"] == "Terminated"

        remaining_color = (
            t.SUCCESS if completed
            else t.ACCENT if running
            else t.TEXT
        )

        return ft.Container(
            height=32,
            padding=ft.Padding.symmetric(horizontal=7),
            bgcolor=t.ACCENT_DARK if running else None,
            border_radius=4,
            content=ft.Row(
                spacing=8,
                vertical_alignment=ft.CrossAxisAlignment.CENTER,
                controls=[
                    ft.Container(
                        expand=1,
                        content=process_label(process["pid"]),
                    ),
                    ft.Container(
                        expand=2,
                        content=state_label(process["state"]),
                    ),
                    number_cell(process["burst"]),
                    number_cell(process["executed"]),
                    number_cell(
                        process["remaining"],
                        remaining_color,
                    ),
                    number_cell(process["waiting"]),
                    progress_cell(process),
                ],
            ),
        )

    header = ft.Container(
        padding=ft.Padding.symmetric(horizontal=7),
        content=ft.Row(
            spacing=8,
            controls=[
                header_cell("Process"),
                header_cell("State", 2),
                header_cell("Burst"),
                header_cell("Executed"),
                header_cell("Remaining"),
                header_cell("Waiting"),
                header_cell("Progress", 2),
            ],
        ),
    )

    rows = [
        process_row(process)
        for process in processes
    ]

    return ft.Column(
        spacing=7,
        controls=[
            header,
            divider(),
            ft.Column(
                height=min(165, max(33, len(rows) * 33)),
                spacing=1,
                scroll=ft.ScrollMode.AUTO,
                controls=rows,
            ),
        ],
    )
