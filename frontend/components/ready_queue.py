import flet as ft

from frontend import theme as t
from frontend.components.common import text


def ready_queue(engine):
    processes = engine.ordered_ready_queue()

    def process_block(process):
        pid = process["pid"]
        remaining = process["remaining"]

        return ft.Container(
            height=32,
            padding=ft.Padding.symmetric(horizontal=9),
            bgcolor=t.SURFACE,
            border_radius=4,
            alignment=ft.Alignment.CENTER,
            content=ft.Row(
                tight=True,
                spacing=7,
                controls=[
                    ft.Container(
                        width=4,
                        height=18,
                        border_radius=2,
                        bgcolor=t.process_color(pid),
                    ),
                    text(
                        f"P{pid}",
                        13,
                        t.process_color(pid),
                        True,
                        True,
                    ),
                    text(
                        f"{remaining}u",
                        12,
                        t.SECONDARY,
                        mono=True,
                    ),
                ],
            ),
        )

    blocks = []

    if not processes:
        blocks.append(
            text(
                "No processes waiting for the CPU",
                12,
                t.MUTED,
            )
        )

    else:
        if engine.algorithm in ("FCFS", "RR"):
            blocks.append(
                text(
                    "Front",
                    11,
                    t.SECONDARY,
                )
            )

        for index, process in enumerate(processes):
            blocks.append(process_block(process))

            if (
                index < len(processes) - 1
                and engine.algorithm != "MLFQ"
            ):
                blocks.append(
                    ft.Icon(
                        ft.Icons.CHEVRON_RIGHT,
                        size=15,
                        color=t.MUTED,
                    )
                )

        if engine.algorithm in ("FCFS", "RR"):
            blocks.append(
                text(
                    "Rear",
                    11,
                    t.SECONDARY,
                )
            )

    title = (
        "Ready by PID"
        if engine.algorithm == "MLFQ"
        else "Ready queue"
    )

    return ft.Container(
        height=44,
        padding=ft.Padding.symmetric(horizontal=10),
        bgcolor=t.BACKGROUND,
        border_radius=5,
        content=ft.Row(
            vertical_alignment=ft.CrossAxisAlignment.CENTER,
            spacing=12,
            controls=[
                text(
                    title,
                    13,
                    t.SECONDARY,
                    True,
                ),
                ft.Container(
                    width=1,
                    height=22,
                    bgcolor=t.BORDER,
                ),
                ft.Row(
                    expand=True,
                    spacing=5,
                    scroll=ft.ScrollMode.AUTO,
                    vertical_alignment=ft.CrossAxisAlignment.CENTER,
                    controls=blocks,
                ),
            ],
        ),
    )
