import flet as ft

from frontend import theme as t
from frontend.components.common import text, caption


def animated_timeline(engine, width):
    total = engine.total_time
    current = engine.current_time

    unit = width / max(total, 1)
    running = engine.running_pid()

    layers = []
    marks = []

    if total <= 12:
        step = 1
    elif total <= 25:
        step = 2
    elif total <= 60:
        step = 5
    elif total <= 120:
        step = 10
    else:
        step = max(1, (total + 11) // 12)

    while step * unit < 34:
        step += 1

    layers.append(
        ft.Container(
            left=0,
            top=9,
            width=width,
            height=52,
            bgcolor=t.BACKGROUND,
            border_radius=3,
        )
    )

    for tick in range(0, total, step):
        position = tick * unit

        layers.append(
            ft.Container(
                left=position,
                top=9,
                width=1,
                height=52,
                bgcolor=t.GRID,
            )
        )

        if tick != 0 and (total - tick) * unit < 32:
            continue

        marks.append(
            ft.Container(
                left=max(0, position - 12),
                top=0,
                width=28,
                alignment=(
                    ft.Alignment.CENTER_LEFT
                    if tick == 0
                    else ft.Alignment.CENTER
                ),
                content=text(
                    tick,
                    12,
                    t.SECONDARY,
                    mono=True,
                ),
            )
        )

    marks.append(
        ft.Container(
            right=0,
            top=0,
            content=text(
                total,
                12,
                t.SECONDARY,
                mono=True,
            ),
        )
    )

    for block in engine.visible_timeline():
        pid = block["pid"]
        start = block["start"]
        end = block["end"]

        block_width = (end - start) * unit

        label = f"P{pid}" if pid else "Idle"

        if block["queue_level"] >= 0 and block_width >= 75:
            label += f' Q{block["queue_level"]}'

        layers.append(
            ft.Container(
                left=start * unit,
                top=9,
                width=max(1, block_width - 1),
                height=52,
                bgcolor=t.process_color(pid),
                border_radius=2,
                alignment=ft.Alignment.CENTER,
                content=(
                    text(
                        label,
                        13,
                        "#101820" if pid else t.TEXT,
                        True,
                        True,
                    )
                    if block_width >= 27
                    else None
                ),
            )
        )

    cursor = min(current * unit, width - 2)

    layers.append(
        ft.Container(
            left=cursor,
            top=2,
            width=2,
            height=66,
            bgcolor="#FFFFFF",
        )
    )

    layers.append(
        ft.Container(
            left=max(0, min(cursor - 3, width - 8)),
            top=0,
            width=8,
            height=8,
            border_radius=4,
            bgcolor="#FFFFFF",
        )
    )

    if engine.finished:
        status = "Completed"
        status_color = t.SUCCESS
    elif engine.playing:
        status = "Running"
        status_color = t.ACCENT
    else:
        status = "Paused"
        status_color = t.WARNING

    cpu_label = f"P{running}" if running else "Idle"

    cpu_color = (
        t.process_color(running)
        if running
        else t.SECONDARY
    )

    indicators = ft.Row(
        spacing=22,
        wrap=True,
        controls=[
            ft.Row(
                tight=True,
                spacing=7,
                controls=[
                    ft.Container(
                        width=8,
                        height=8,
                        border_radius=4,
                        bgcolor=status_color,
                    ),
                    text(status, 13, status_color, True),
                ],
            ),
            text(
                f"Time  {current} / {total}",
                13,
                t.TEXT,
                mono=True,
            ),
            text(
                f"CPU  {cpu_label}",
                13,
                cpu_color,
                True,
                True,
            ),
            text(
                f"{engine.progress * 100:.0f}% complete",
                13,
                t.SECONDARY,
            ),
        ],
    )

    chart = ft.Row(
        scroll=ft.ScrollMode.AUTO,
        controls=[
            ft.Column(
                spacing=4,
                controls=[
                    ft.Stack(
                        width=width,
                        height=70,
                        controls=layers,
                    ),
                    ft.Stack(
                        width=width,
                        height=20,
                        controls=marks,
                    ),
                ],
            ),
        ],
    )

    return ft.Column(
        spacing=8,
        controls=[
            indicators,
            chart,
            ft.Container(
                padding=ft.Padding.symmetric(vertical=4),
                content=ft.Row(
                    spacing=9,
                    vertical_alignment=ft.CrossAxisAlignment.CENTER,
                    controls=[
                        ft.Container(
                            width=3,
                            height=20,
                            border_radius=2,
                            bgcolor=t.ACCENT,
                        ),
                        ft.Container(
                            expand=True,
                            content=text(
                                engine.status_message(),
                                13,
                                t.TEXT,
                            ),
                        ),
                    ],
                ),
            ),
        ],
    )
