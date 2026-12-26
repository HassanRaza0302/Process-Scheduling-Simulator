import flet as ft

from frontend import theme as t
from frontend.components.navigation import navigation
from frontend.components.simulator import simulator_view
from frontend.components.comparison import comparison_view
from frontend.components.guide import guide_view


def main(page: ft.Page):
    page.title = "Process Scheduling Simulator"
    page.bgcolor = t.BACKGROUND
    page.theme_mode = ft.ThemeMode.DARK
    page.padding = 0
    page.spacing = 0

    processes = [
        {"pid": 1, "arrival": 0, "burst": 8, "priority": 3},
        {"pid": 2, "arrival": 1, "burst": 4, "priority": 1},
        {"pid": 3, "arrival": 2, "burst": 6, "priority": 4},
        {"pid": 4, "arrival": 3, "burst": 2, "priority": 2},
        {"pid": 5, "arrival": 4, "burst": 3, "priority": 0},
    ]

    settings = {
        "algorithm": "FCFS",
        "quantum": 2,
    }

    header = ft.Container()

    workspace = ft.Column(
        expand=True,
        spacing=0,
        scroll=ft.ScrollMode.AUTO,
        horizontal_alignment=ft.CrossAxisAlignment.STRETCH,
    )

    shell = ft.Column(
        expand=True,
        spacing=0,
        horizontal_alignment=ft.CrossAxisAlignment.STRETCH,
        controls=[header, workspace],
    )

    page.add(shell)

    def change_view(key):
        page.on_resize = None

        header.content = navigation(key, change_view)

        if key == "simulator":
            content = simulator_view(
                page, processes, settings
            )

        elif key == "comparison":
            content = comparison_view(
                page,
                processes,
                settings["quantum"],
            )

        else:
            content = guide_view()

        workspace.controls = [content]

        page.update()

    change_view("simulator")


if __name__ == "__main__":
    ft.run(main)
