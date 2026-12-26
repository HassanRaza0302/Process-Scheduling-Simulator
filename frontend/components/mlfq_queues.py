import flet as ft

from frontend import theme as t
from frontend.components.common import text
from frontend.mlfq_history import queues_at, QUANTA


def mlfq_queues(engine):
    queues = queues_at(engine)

    current_level = engine.current_queue()

    snapshot = {
        p["pid"]: p
        for p in engine.process_snapshot()
    }

    def process_block(pid):
        process = snapshot[pid]

        return ft.Container(
            height=27,
            padding=ft.Padding.symmetric(horizontal=7),
            bgcolor=t.SURFACE,
            border_radius=4,
            alignment=ft.Alignment.CENTER,
            content=ft.Row(
                tight=True,
                spacing=5,
                controls=[
                    ft.Container(
                        width=3,
                        height=15,
                        border_radius=2,
                        bgcolor=t.process_color(pid),
                    ),
                    text(
                        f"P{pid}",
                        12,
                        t.process_color(pid),
                        True,
                        True,
                    ),
                    text(
                        f'{process["remaining"]}u',
                        11,
                        t.SECONDARY,
                        mono=True,
                    ),
                ],
            ),
        )

    def queue_panel(level):
        members = queues[level]
        active = current_level == level

        descriptions = [
            "High",
            "Medium",
            "Low",
        ]

        process_controls = [
            process_block(pid)
            for pid in members
        ]

        if not process_controls:
            process_controls = [
                text("Empty", 12, t.MUTED)
            ]

        header = ft.Row(
            spacing=7,
            controls=[
                ft.Container(
                    width=4,
                    height=15,
                    border_radius=2,
                    bgcolor=t.queue_color(level),
                ),
                text(
                    f"Q{level}",
                    13,
                    t.queue_color(level),
                    True,
                    True,
                ),
                text(
                    descriptions[level],
                    12,
                    t.SECONDARY,
                ),
                ft.Container(expand=True),
                text(
                    f"Quantum {QUANTA[level]}",
                    11,
                    t.SECONDARY,
                ),
            ],
        )

        queue_items = ft.Row(
            height=30,
            spacing=5,
            scroll=ft.ScrollMode.AUTO,
            vertical_alignment=ft.CrossAxisAlignment.CENTER,
            controls=process_controls,
        )

        return ft.Container(
            expand=True,
            padding=9,
            border_radius=5,
            bgcolor=(
                t.ACCENT_DARK if active
                else t.BACKGROUND
            ),
            content=ft.Column(
                spacing=5,
                tight=True,
                controls=[
                    header,
                    queue_items,
                ],
            ),
        )

    return ft.Row(
        spacing=8,
        vertical_alignment=ft.CrossAxisAlignment.START,
        controls=[
            queue_panel(0),
            queue_panel(1),
            queue_panel(2),
        ],
    )
