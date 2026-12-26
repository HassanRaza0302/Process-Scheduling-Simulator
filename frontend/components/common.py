import flet as ft

from frontend import theme as t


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


def heading(value):
    return text(
        value,
        size=t.HEADING_SIZE,
        bold=True,
    )


def caption(value):
    return text(
        value,
        size=t.CAPTION_SIZE,
        color=t.SECONDARY,
    )


def divider():
    return ft.Container(
        height=1,
        bgcolor=t.DIVIDER,
    )


def panel(content, padding=16, expand=False):
    return ft.Container(
        content=content,
        padding=padding,
        bgcolor=t.WORKSPACE,
        border_radius=t.PANEL_RADIUS,
        expand=expand,
    )


def process_marker(pid):
    return ft.Container(
        width=11,
        height=11,
        border_radius=2,
        bgcolor=t.process_color(pid),
    )


def process_label(pid):
    return ft.Row(
        tight=True,
        spacing=8,
        controls=[
            process_marker(pid),
            text(f"P{pid}", 13, t.TEXT, True, True),
        ],
    )


def state_label(state):
    return ft.Row(
        tight=True,
        spacing=7,
        controls=[
            ft.Container(
                width=7,
                height=7,
                border_radius=4,
                bgcolor=t.state_color(state),
            ),
            text(state, 13, t.state_color(state)),
        ],
    )


def action_button(title, icon, on_click,
                  primary=False, danger=False):

    background = t.ACCENT if primary else t.SURFACE

    foreground = (
        t.ACCENT_TEXT if primary
        else t.ERROR if danger
        else t.TEXT
    )

    return ft.Container(
        height=40,
        padding=ft.Padding.symmetric(horizontal=14),
        border_radius=t.CONTROL_RADIUS,
        bgcolor=background,
        on_click=on_click,
        content=ft.Row(
            tight=True,
            alignment=ft.MainAxisAlignment.CENTER,
            spacing=8,
            controls=[
                ft.Icon(
                    icon,
                    size=18,
                    color=foreground,
                ),
                text(
                    title,
                    13,
                    foreground,
                    bold=True,
                ),
            ],
        ),
    )


def metric(label, value, color=t.TEXT):
    return ft.Column(
        tight=True,
        spacing=5,
        controls=[
            caption(label),
            text(
                value,
                size=21,
                color=color,
                bold=True,
                mono=True,
            ),
        ],
    )
