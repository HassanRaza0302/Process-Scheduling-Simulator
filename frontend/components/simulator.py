import asyncio

import flet as ft

from frontend.playback import PlaybackEngine
from frontend.components.ready_queue import ready_queue
from frontend.components.mlfq_queues import mlfq_queues
from frontend.components.process_monitor import process_monitor
from frontend.components.playback_controls import playback_controls
from frontend.components.timeline import animated_timeline

from frontend import theme as t
from frontend.components.process_editor import process_editor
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
    priority_mode = settings.get(
        "priority_mode", "nonpreemptive"
    )
    aging_enabled = settings.get("aging_interval", 0) > 0
    result = None
    engine = None
    timeline_area = ft.Container()
    monitor_area = ft.Container()
    queue_area = ft.Container(visible=False)
    statistics_area = ft.Container()
    monitor_title = heading("Process timings")

    def stop_playback():
        nonlocal engine

        if engine is not None:
            engine.pause()

        engine = None
        settings["playback_token"] = None

    def refresh_timeline():
        sync_controls()

        if engine is not None and not engine.finished:
            queue_area.visible = True
            if engine.algorithm == "MLFQ":
                queue_area.content = mlfq_queues(engine)
            else:
                queue_area.content = ready_queue(engine)
        else:
            queue_area.visible = False
            queue_area.content = None

        if engine is not None and not engine.finished:
            monitor_title.value = "Live process monitor"
            monitor_area.content = process_monitor(engine)
            statistics_area.content = live_statistics()
        else:
            monitor_title.value = "Process timings"
            monitor_area.content = result_table()
            statistics_area.content = statistics()

        if engine is None:
            timeline_area.content = ft.Container(
                height=140,
                bgcolor=t.BACKGROUND,
                border_radius=4,
                alignment=ft.Alignment.CENTER,
                content=text(
                    "Run the simulation to view CPU execution.",
                    14,
                    t.SECONDARY,
                ),
            )
            return

        available = page.width or 1450

        if available >= 1050:
            width = max(480, int(available - 485))
        else:
            width = max(420, int(available - 100))

        timeline_area.content = animated_timeline(
            engine, width
        )

    async def animate(active_engine, token):
        while (
            active_engine is engine
            and active_engine.playing
            and settings.get("playback_token") is token
        ):
            await asyncio.sleep(active_engine.delay)

            if (
                active_engine is not engine
                or settings.get("playback_token") is not token
                or not active_engine.playing
            ):
                return

            active_engine.tick()

            if active_engine.finished:
                build()
            else:
                refresh_timeline()

            page.update()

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

    aging_interval = ft.TextField(
        label="Aging interval",
        value=str(settings.get("aging_interval", 0) or 5),
        width=140,
        height=46,
        text_size=14,
        color=t.TEXT,
        border_color=t.BORDER,
        focused_border_color=t.ACCENT,
        bgcolor=t.SURFACE,
    )

    def change_priority_mode(mode):
        nonlocal priority_mode, result

        if priority_mode == mode:
            return

        stop_playback()
        priority_mode = mode
        result = None
        message.value = ""
        build()
        page.update()

    def toggle_aging(e):
        nonlocal aging_enabled, result

        stop_playback()
        aging_enabled = bool(e.control.value)
        result = None
        message.value = ""
        build()
        page.update()

    def priority_mode_button(key, label):
        active = priority_mode == key

        return ft.Container(
            padding=8,
            border_radius=4,
            bgcolor=t.ACCENT_DARK if active else t.SURFACE,
            on_click=lambda e: change_priority_mode(key),
            content=text(
                label,
                12,
                t.ACCENT if active else t.SECONDARY,
                active,
            ),
        )

    def priority_controls():
        if selected != "Priority":
            return ft.Container(visible=False)

        aging_interval.visible = aging_enabled

        descriptions = {
            "nonpreemptive":
                "The running process finishes first.",
            "preemptive":
                "Higher priority can interrupt execution.",
            "rr":
                "Equal priorities share CPU time.",
        }

        return ft.Column(
            spacing=8,
            controls=[
                caption("Priority mode"),
                ft.Row(
                    spacing=5,
                    wrap=True,
                    controls=[
                        priority_mode_button(
                            "nonpreemptive",
                            "Non-preemptive",
                        ),
                        priority_mode_button(
                            "preemptive",
                            "Preemptive",
                        ),
                        priority_mode_button(
                            "rr",
                            "Round Robin",
                        ),
                    ],
                ),
                caption(descriptions[priority_mode]),
                ft.Row(
                    spacing=10,
                    wrap=True,
                    controls=[
                        ft.Checkbox(
                            label="Aging",
                            value=aging_enabled,
                            active_color=t.ACCENT,
                            on_change=toggle_aging,
                        ),
                    ],
                ),
                ft.Row(
                    spacing=10,
                    wrap=True,
                    visible=aging_enabled or priority_mode == "rr",
                    controls=[
                        aging_interval,
                        quantum,
                    ],
                ),
            ],
        )

    def choose_algorithm(key):
        nonlocal selected, result

        stop_playback()
        selected = key
        settings["algorithm"] = key

        quantum.visible = (
            key == "RR"
            or (key == "Priority" and priority_mode == "rr")
        )
        result = None
        message.value = ""

        build()
        page.update()

    def execute(e):
        nonlocal result, engine

        if editor_busy():
            message.value = "Finish process editing before running."
            page.update()
            return

        stop_playback()

        if not processes:
            message.value = "Add at least one process."
            result = None
            build()
            page.update()
            return

        try:
            q = settings.get("quantum", 2)
            interval = 0
            field_name = "quantum"

            if selected == "RR" or (
                selected == "Priority"
                and priority_mode == "rr"
            ):
                q = int(quantum.value)

                if not 1 <= q <= 2147483647:
                    raise ValueError

            if selected == "Priority" and aging_enabled:
                field_name = "aging interval"
                interval = int(aging_interval.value)

                if not 1 <= interval <= 2147483647:
                    raise ValueError

            options = {}

            if selected == "Priority":
                options["priority_mode"] = priority_mode
                options["aging_interval"] = interval

            result = run_algorithm(
                selected,
                processes,
                quantum=q,
                **options,
            )

            settings["quantum"] = q

            if selected == "Priority":
                settings["priority_mode"] = priority_mode
                settings["aging_interval"] = interval

            engine = PlaybackEngine(result)
            engine.play()

            token = object()
            settings["playback_token"] = token

            message.value = ""

        except (ValueError, TypeError):
            result = None
            message.value = (
                f"Enter a whole number from 1 to 2147483647 "
                f"for the {field_name}."
            )

        except SimulationError as error:
            result = None
            message.value = str(error)

        build()
        page.update()

        if engine is not None and engine.playing:
            page.run_task(animate, engine, token)

    def reset(e):
        nonlocal result

        stop_playback()
        result = None
        message.value = ""

        build()
        page.update()

    def algorithm_button(key):

        active = selected == key

        return ft.Container(
            padding=8,
            border_radius=4,
            alignment=ft.Alignment.CENTER,
            bgcolor=t.ACCENT_DARK if active else t.SURFACE,
            on_click=lambda e: choose_algorithm(key),
            content=text(
                key,
                13,
                t.ACCENT if active else t.SECONDARY,
                bold=active,
            ),
        )

    def workload_changed():
        nonlocal result

        stop_playback()
        result = None
        message.value = ""

        build()
        page.update()

    editor, set_editor_locked, editor_busy = process_editor(
        page,
        processes,
        workload_changed,
    )

    def pause_animation():
        settings["playback_token"] = None

        if engine is not None:
            engine.pause()

    def refresh_controls():
        build()
        page.update()

    def controls_available():
        if editor_busy():
            message.value = "Finish editing the workload first."
            page.update()
            return False

        message.value = ""
        return True

    def resume_animation():
        if engine is None:
            return

        if not controls_available():
            return

        pause_animation()
        engine.play()

        token = object()
        settings["playback_token"] = token

        build()
        page.update()

        page.run_task(animate, engine, token)

    toolbar, sync_controls = playback_controls(
        page=page,
        get_engine=lambda: engine,
        resume=resume_animation,
        pause=pause_animation,
        refresh=refresh_controls,
        can_play=controls_available,
    )

    def live_statistics():
        snapshot = engine.process_snapshot()

        running = engine.running_pid()

        ready = sum(
            1 for p in snapshot
            if p["state"] == "Ready"
        )

        completed = sum(
            1 for p in snapshot
            if p["state"] == "Terminated"
        )

        utilization = engine.cpu_utilization()

        return ft.Row(
            spacing=20,
            wrap=True,
            alignment=ft.MainAxisAlignment.SPACE_BETWEEN,
            controls=[
                metric(
                    "Running",
                    f"P{running}" if running else "Idle",
                    t.process_color(running)
                    if running else t.SECONDARY,
                ),
                metric(
                    "Ready",
                    str(ready),
                ),
                metric(
                    "Completed",
                    f"{completed} / {len(snapshot)}",
                    t.ACCENT,
                ),
                metric(
                    "CPU utilization",
                    f"{utilization:.1f}%",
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

            if result is not None and engine is not None and engine.finished:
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
        if result is None or engine is None or not engine.finished:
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
        quantum.visible = (
            selected == "RR"
            or (
                selected == "Priority"
                and priority_mode == "rr"
            )
        )

        set_editor_locked(
            engine is not None and engine.playing
        )

        refresh_timeline()

        algorithm_selector = ft.Column(
            spacing=5,
            controls=[
                ft.Row(
                    spacing=5,
                    controls=[
                        ft.Container(
                            expand=True,
                            content=algorithm_button(key),
                        )
                        for key in group
                    ],
                )
                for group in (
                    ("FCFS", "SJF", "SRTN"),
                    ("Priority", "RR", "MLFQ"),
                )
            ],
        )

        process_panel = panel(
            ft.Column(
                spacing=8,
                controls=[
                    editor,
                    divider(),
                    caption("Scheduling algorithm"),
                    algorithm_selector,
                    priority_controls(),
                    *([quantum] if selected == "RR" else []),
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
                spacing=11,
                controls=[
                    heading(t.ALGORITHM_NAMES[selected]),
                    caption("CPU execution timeline"),
                    timeline_area,
                    toolbar,
                    queue_area,
                    divider(),
                    statistics_area,
                    divider(),
                    monitor_title,
                    monitor_area,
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
