import flet as ft

from frontend import theme as t


NAV_ITEMS = (
    ("simulator", "Simulator", ft.Icons.PLAY_CIRCLE_OUTLINE),
    ("comparison", "Comparison", ft.Icons.BAR_CHART),
    ("guide", "Algorithm Guide", ft.Icons.MENU_BOOK_OUTLINED),
)


def navigation(active, on_change):

    def nav_item(key, title, icon):
        selected = active == key

        foreground = t.ACCENT if selected else t.SECONDARY

        return ft.Container(
            on_click=lambda e, target=key: on_change(target),
            content=ft.Column(
                spacing=0,
                tight=True,
                controls=[
                    ft.Container(
                        height=49,
                        padding=12,
                        alignment=ft.Alignment.CENTER,
                        content=ft.Row(
                            tight=True,
                            spacing=8,
                            controls=[
                                ft.Icon(
                                    icon,
                                    size=18,
                                    color=foreground,
                                ),
                                ft.Text(
                                    title,
                                    size=14,
                                    color=foreground,
                                    weight=(
                                        ft.FontWeight.BOLD
                                        if selected
                                        else ft.FontWeight.NORMAL
                                    ),
                                ),
                            ],
                        ),
                    ),
                    ft.Container(
                        height=3,
                        width=(
                            155 if key == "guide"
                            else 135
                        ),
                        bgcolor=(
                            t.ACCENT
                            if selected
                            else t.WORKSPACE
                        ),
                    ),
                ],
            ),
        )

    brand = ft.Row(
        tight=True,
        spacing=11,
        controls=[
            ft.Icon(
                ft.Icons.MEMORY,
                size=25,
                color=t.ACCENT,
            ),
            ft.Text(
                "Process Scheduling Simulator",
                size=18,
                weight=ft.FontWeight.BOLD,
                color=t.TEXT,
            ),
        ],
    )

    tabs = ft.Row(
        tight=True,
        spacing=8,
        controls=[
            nav_item(key, title, icon)
            for key, title, icon in NAV_ITEMS
        ],
    )

    return ft.Column(
        spacing=0,
        tight=True,
        controls=[
            ft.Container(
                bgcolor=t.WORKSPACE,
                padding=ft.Padding.symmetric(horizontal=18),
                content=ft.Row(
                    alignment=ft.MainAxisAlignment.SPACE_BETWEEN,
                    vertical_alignment=ft.CrossAxisAlignment.CENTER,
                    wrap=True,
                    spacing=20,
                    controls=[
                        brand,
                        tabs,
                    ],
                ),
            ),
            ft.Container(
                height=1,
                bgcolor=t.BORDER,
            ),
        ],
    )
