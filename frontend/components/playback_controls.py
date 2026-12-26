import flet as ft

from frontend import theme as t


def playback_controls(
    page,
    get_engine,
    resume,
    pause,
    refresh,
    can_play,
):
    dragging = False
    drag_engine = None

    def restart(e):
        engine = get_engine()

        if engine is None or not can_play():
            return

        pause()
        engine.reset()
        refresh()

    def previous(e):
        engine = get_engine()

        if engine is None or not can_play():
            return

        pause()
        engine.step_backward()
        refresh()

    def next_step(e):
        engine = get_engine()

        if engine is None or not can_play():
            return

        pause()
        engine.step_forward()
        refresh()

    def toggle(e):
        engine = get_engine()

        if engine is None or not can_play():
            return

        if engine.playing:
            pause()
            refresh()
        else:
            resume()

    def change_speed(e):
        engine = get_engine()

        if engine is None:
            return

        speeds = engine.SPEEDS
        index = speeds.index(engine.speed)

        next_speed = speeds[(index + 1) % len(speeds)]

        engine.set_speed(next_speed)
        sync()
        page.update()

    def begin_seek(e):
        nonlocal dragging, drag_engine

        engine = get_engine()

        if engine is None or not can_play():
            return

        dragging = True
        drag_engine = engine

        pause()

    def seek_preview(e):
        engine = get_engine()

        if engine is None or engine is not drag_engine:
            return

        position = round(e.control.value)

        clock.value = f"{position} / {engine.total_time}"
        page.update()

    def finish_seek(e):
        nonlocal dragging, drag_engine

        engine = get_engine()
        original = drag_engine

        dragging = False
        drag_engine = None

        if engine is None or engine is not original:
            return

        pause()
        engine.seek(round(e.control.value))
        refresh()

    def control(icon, tooltip, callback, primary=False):
        return ft.IconButton(
            icon=icon,
            tooltip=tooltip,
            icon_size=23 if primary else 20,
            icon_color=t.ACCENT if primary else t.SECONDARY,
            bgcolor=t.ACCENT_DARK if primary else t.SURFACE,
            width=39,
            height=39,
            padding=7,
            on_click=callback,
        )

    restart_button = control(
        ft.Icons.RESTART_ALT,
        "Restart simulation",
        restart,
    )

    previous_button = control(
        ft.Icons.SKIP_PREVIOUS,
        "Previous time unit",
        previous,
    )

    play_button = control(
        ft.Icons.PLAY_ARROW,
        "Play",
        toggle,
        primary=True,
    )

    next_button = control(
        ft.Icons.SKIP_NEXT,
        "Next time unit",
        next_step,
    )

    slider = ft.Slider(
        min=0,
        max=1,
        value=0,
        divisions=1,
        expand=True,
        active_color=t.ACCENT,
        inactive_color=t.BORDER,
        on_change_start=begin_seek,
        on_change=seek_preview,
        on_change_end=finish_seek,
    )

    speed_text = ft.Text(
        "1x",
        size=13,
        color=t.ACCENT,
        weight=ft.FontWeight.BOLD,
        font_family=t.MONO,
    )

    speed_button = ft.Container(
        width=65,
        height=37,
        bgcolor=t.SURFACE,
        border_radius=5,
        alignment=ft.Alignment.CENTER,
        content=speed_text,
        on_click=change_speed,
    )

    clock = ft.Text(
        "0 / 0",
        size=13,
        color=t.TEXT,
        font_family=t.MONO,
    )

    toolbar = ft.Row(
        visible=False,
        spacing=7,
        vertical_alignment=ft.CrossAxisAlignment.CENTER,
        controls=[
            restart_button,
            previous_button,
            play_button,
            next_button,
            slider,
            ft.Container(
                width=120,
                alignment=ft.Alignment.CENTER,
                content=clock,
            ),
            speed_button,
        ],
    )

    def sync():
        nonlocal dragging, drag_engine

        engine = get_engine()

        toolbar.visible = engine is not None

        if engine is None:
            dragging = False
            drag_engine = None
            return

        if drag_engine is not None and drag_engine is not engine:
            dragging = False
            drag_engine = None

        if engine.playing:
            play_button.icon = ft.Icons.PAUSE
            play_button.tooltip = "Pause simulation"

        elif engine.finished:
            play_button.icon = ft.Icons.REPLAY
            play_button.tooltip = "Replay simulation"

        else:
            play_button.icon = ft.Icons.PLAY_ARROW
            play_button.tooltip = "Resume simulation"

        previous_button.disabled = engine.current_time == 0
        next_button.disabled = engine.finished

        speed_text.value = f"{engine.speed:g}x"

        if not dragging:
            slider.max = max(1, engine.total_time)

            slider.divisions = (
                engine.total_time
                if 0 < engine.total_time <= 1000
                else None
            )

            slider.value = engine.current_time

            clock.value = (
                f"{engine.current_time} / {engine.total_time}"
            )

    return toolbar, sync
