import asyncio

import flet as ft

from frontend import theme as t
from frontend.backend_client import compare_all, SimulationError
from frontend.comparison_playback import ComparisonPlayback

from frontend.components.common import (
    text,
    caption,
    divider,
)

from frontend.components.playback_controls import (
    playback_controls,
)


def comparison_view(
    page,
    processes,
    quantum=2,
    priority_mode="nonpreemptive",
    aging_interval=0,
):
    priority_names = {
        "nonpreemptive": "Non-preemptive",
        "preemptive": "Preemptive",
        "rr": "Round Robin",
    }

    priority_label = priority_names.get(
        priority_mode,
        priority_mode,
    )

    aging_label = (
        f"Aging every {aging_interval} units"
        if aging_interval > 0
        else "Aging off"
    )


    if not processes:
        return ft.Container(
            padding=25,
            content=text(
                "Add processes in the Simulator before comparing algorithms.",
                15,
                t.SECONDARY,
            ),
        )

    try:
        data = compare_all(
            processes,
            quantum,
            priority_mode=priority_mode,
            aging_interval=aging_interval,
        )
        engine = ComparisonPlayback(data)

    except (SimulationError, ValueError) as error:
        return ft.Container(
            padding=25,
            content=text(str(error), 15, t.ERROR),
        )

    # Display completed results when the screen first opens.
    engine.seek(engine.total_time)

    root = ft.Column(
        spacing=0,
        horizontal_alignment=ft.CrossAxisAlignment.STRETCH,
    )

    chart_area = ft.Container()
    legend_area = ft.Container()
    summary_area = ft.Container()

    detail = text(
        "Select a process or execution block to inspect it.",
        13,
        t.SECONDARY,
    )

    selected_pid = None
    animation_token = None

    metrics = (
        ("average_waiting", "Avg. waiting"),
        ("average_turnaround", "Avg. turnaround"),
        ("average_response", "Avg. response"),
    )

    best = {
        key: engine.best_algorithms(key)
        for key, label in metrics
    }

    rankings = {
        row["algorithm"]: row["rank"]
        for row in engine.rankings()
    }

    def pause():
        nonlocal animation_token

        animation_token = None
        engine.pause()

    async def animate(token):
        while engine.playing and animation_token is token:
            await asyncio.sleep(engine.delay)

            if (
                animation_token is not token
                or not engine.playing
                or page.on_resize is not resize
            ):
                return

            engine.tick()
            refresh()

    def resume():
        nonlocal animation_token

        pause()
        engine.play()

        token = object()
        animation_token = token

        refresh()
        page.run_task(animate, token)

    def select_process(pid):
        nonlocal selected_pid

        if selected_pid == pid:
            selected_pid = None

            detail.value = (
                "Select a process or execution block to inspect it."
            )

        else:
            selected_pid = pid

            process = next(
                p for p in processes
                if p["pid"] == pid
            )

            detail.value = (
                f"P{pid}     "
                f"Arrival {process['arrival']}     "
                f"Burst {process['burst']}     "
                f"Priority {process['priority']}"
            )

        refresh()

    def inspect(algorithm, block):
        nonlocal selected_pid

        pid = block["pid"]
        selected_pid = pid

        start = block["start"]
        end = block["end"]

        name = f"P{pid}" if pid else "Idle"

        information = (
            f"{algorithm}     {name}     "
            f"Start {start}     End {end}     "
            f"Duration {end - start}"
        )

        if block["queue_level"] >= 0:
            information += f"     Q{block['queue_level']}"

        detail.value = information
        refresh()

    def clear_selection(e):
        nonlocal selected_pid

        selected_pid = None

        detail.value = (
            "Select a process or execution block to inspect it."
        )

        refresh()

    def build_legend():
        items = []

        for process in processes:
            pid = process["pid"]

            active = selected_pid in (None, pid)

            items.append(
                ft.Container(
                    padding=6,
                    border_radius=4,
                    bgcolor=(
                        t.SURFACE
                        if selected_pid == pid
                        else t.WORKSPACE
                    ),
                    on_click=lambda e, p=pid: select_process(p),
                    content=ft.Row(
                        tight=True,
                        spacing=7,
                        controls=[
                            ft.Container(
                                width=10,
                                height=10,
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
                            caption(
                                f'{process["burst"]} units'
                            ),
                        ],
                    ),
                )
            )

        return ft.Row(
            spacing=15,
            scroll=ft.ScrollMode.AUTO,
            controls=items,
        )

    def build_chart():
        available = page.width or 1450

        name_width = 105
        metric_width = 112
        gap = 12

        chart_width = max(
            580,
            int(
                available
                - name_width
                - 3 * metric_width
                - 4 * gap
                - 90
            ),
        )

        total = engine.total_time
        current = engine.current_time
        unit = chart_width / max(total, 1)

        step = 1

        for candidate in (
            1, 2, 5, 10, 20, 50, 100,
            200, 500, 1000, 2000, 5000,
            10000, 20000, 50000, 100000,
        ):
            step = candidate

            if step * unit >= 55:
                break

        def ruler():
            marks = []

            minor_step = max(1, step // 2)

            for tick in range(0, total, minor_step):
                position = tick * unit
                major = tick % step == 0

                marks.append(
                    ft.Container(
                        left=position,
                        bottom=0,
                        width=1,
                        height=8 if major else 4,
                        bgcolor=t.MUTED if major else t.BORDER,
                    )
                )

                if not major:
                    continue

                if (total - tick) * unit < 42:
                    continue

                marks.append(
                    ft.Container(
                        left=max(0, position - 20),
                        top=0,
                        width=40,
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
                        t.TEXT,
                        mono=True,
                    ),
                )
            )

            marks.append(
                ft.Container(
                    right=0,
                    bottom=0,
                    width=1,
                    height=8,
                    bgcolor=t.MUTED,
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
                height=29,
                controls=marks,
            )

        def timeline(algorithm):
            layers = [
                ft.Container(
                    left=0,
                    top=2,
                    width=chart_width,
                    height=34,
                    bgcolor=t.BACKGROUND,
                    border_radius=2,
                )
            ]

            for tick in range(0, total, step):
                layers.append(
                    ft.Container(
                        left=tick * unit,
                        top=2,
                        width=1,
                        height=34,
                        bgcolor=t.GRID,
                    )
                )

            for block in engine.timeline(algorithm):
                pid = block["pid"]

                start = block["start"]
                end = block["end"]

                width = (end - start) * unit

                active = selected_pid in (None, pid)

                color = (
                    t.process_color(pid)
                    if active
                    else "#35414D"
                )

                foreground = (
                    "#111820"
                    if active and pid
                    else t.SECONDARY
                )

                label = f"P{pid}" if pid else "Idle"

                layers.append(
                    ft.Container(
                        left=start * unit,
                        top=2,
                        width=max(1, width - 1),
                        height=34,
                        bgcolor=color,
                        border_radius=2,
                        alignment=ft.Alignment.CENTER,
                        content=(
                            text(
                                label,
                                12,
                                foreground,
                                True,
                                True,
                            )
                            if width >= max(26, len(label) * 8)
                            else None
                        ),
                        on_click=lambda e, a=algorithm, b=block:
                            inspect(a, b),
                    )
                )

            if not engine.finished:
                cursor = min(
                    current * unit,
                    chart_width - 2,
                )

                layers.append(
                    ft.Container(
                        left=cursor,
                        top=0,
                        width=2,
                        height=38,
                        bgcolor="#FFFFFF",
                    )
                )

            return ft.Stack(
                width=chart_width,
                height=38,
                controls=layers,
            )

        def metric_cell(value, highlighted=False):
            return ft.Container(
                width=metric_width,
                alignment=ft.Alignment.CENTER_RIGHT,
                content=text(
                    value,
                    14,
                    t.ACCENT if highlighted else t.TEXT,
                    highlighted,
                    True,
                ),
            )

        def heading_cell(value):
            return ft.Container(
                width=metric_width,
                alignment=ft.Alignment.CENTER_RIGHT,
                content=text(value, 12, t.SECONDARY),
            )

        if engine.finished:
            headings = [
                heading_cell(label)
                for key, label in metrics
            ]
        else:
            headings = [
                heading_cell("Running"),
                heading_cell("Completed"),
                heading_cell("CPU usage"),
            ]

        rows = [
            ft.Row(
                spacing=gap,
                controls=[
                    ft.Container(
                        width=name_width,
                        content=caption("Algorithm"),
                    ),
                    ruler(),
                    *headings,
                ],
            )
        ]

        for result in data["results"]:
            algorithm = result["algorithm"]

            winner = (
                engine.finished
                and algorithm in best["average_waiting"]
            )

            if engine.finished:
                values = [
                    metric_cell(
                        f"{result[key]:.2f}",
                        algorithm in best[key],
                    )
                    for key, label in metrics
                ]

            else:
                pid = engine.running_pid(algorithm)

                completed = engine.completed_count(
                    algorithm
                )

                utilization = engine.utilization(
                    algorithm
                )

                values = [
                    metric_cell(
                        f"P{pid}" if pid else "Idle"
                    ),
                    metric_cell(
                        f"{completed}/{len(processes)}"
                    ),
                    metric_cell(
                        f"{utilization:.1f}%"
                    ),
                ]

            rows.append(
                ft.Row(
                    spacing=gap,
                    controls=[
                        ft.Container(
                            width=name_width,
                            content=ft.Row(
                                spacing=6,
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
                                        algorithm,
                                        13,
                                        t.ACCENT if winner
                                        else t.TEXT,
                                        True,
                                    ),
                                ],
                            ),
                        ),
                        timeline(algorithm),
                        *values,
                    ],
                )
            )

        return ft.Row(
            scroll=ft.ScrollMode.AUTO,
            controls=[
                ft.Column(
                    spacing=8,
                    controls=rows,
                )
            ],
        )

    def build_summary():
        if not engine.finished:
            status = (
                "Playing" if engine.playing
                else "Paused"
            )

            return ft.Row(
                spacing=18,
                wrap=True,
                controls=[
                    text(status, 13, t.ACCENT, True),
                    caption(
                        "All six algorithms share the same simulation clock."
                    ),
                    text(
                        f"{engine.progress * 100:.0f}% complete",
                        13,
                        t.TEXT,
                        mono=True,
                    ),
                ],
            )

        summaries = []

        for key, title in metrics:
            winning_names = ", ".join(best[key])

            lowest = min(
                result[key]
                for result in data["results"]
            )

            summaries.append(
                ft.Row(
                    tight=True,
                    spacing=8,
                    controls=[
                        caption(title),
                        text(
                            winning_names,
                            13,
                            t.ACCENT,
                            True,
                        ),
                        text(
                            f"{lowest:.2f}",
                            13,
                            t.TEXT,
                            mono=True,
                        ),
                    ],
                )
            )

        return ft.Row(
            spacing=26,
            wrap=True,
            alignment=ft.MainAxisAlignment.SPACE_BETWEEN,
            controls=summaries,
        )

    def refresh():
        chart_area.content = build_chart()
        legend_area.content = build_legend()
        summary_area.content = build_summary()

        sync_controls()
        page.update()

    def resize(e):
        refresh()

    toolbar, sync_controls = playback_controls(
        page=page,
        get_engine=lambda: engine,
        resume=resume,
        pause=pause,
        refresh=refresh,
        can_play=lambda: True,
    )

    page.on_resize = resize

    introduction = ft.Row(
        spacing=18,
        wrap=True,
        controls=[
            text(
                "Algorithm comparison",
                19,
                t.TEXT,
                True,
            ),
            caption(f"{len(processes)} processes"),
            caption(f"{engine.total_time} time units"),
            caption(f"RR quantum {quantum}"),
            caption(f"Priority: {priority_label}"),
            caption(aging_label),
        ],
    )

    inspection = ft.Row(
        spacing=18,
        wrap=True,
        controls=[
            detail,
            ft.Container(
                padding=5,
                on_click=clear_selection,
                content=text(
                    "Clear selection",
                    13,
                    t.ACCENT,
                ),
            ),
        ],
    )

    chart_area.content = build_chart()
    legend_area.content = build_legend()
    summary_area.content = build_summary()

    sync_controls()

    workspace = ft.Container(
        bgcolor=t.WORKSPACE,
        padding=14,
        border_radius=t.PANEL_RADIUS,
        content=ft.Column(
            spacing=10,
            controls=[
                legend_area,
                divider(),
                chart_area,
                divider(),
                toolbar,
                inspection,
            ],
        ),
    )

    root.controls = [
        ft.Container(
            padding=16,
            content=ft.Column(
                spacing=12,
                horizontal_alignment=(
                    ft.CrossAxisAlignment.STRETCH
                ),
                controls=[
                    introduction,
                    workspace,
                    summary_area,
                ],
            ),
        )
    ]

    return root
