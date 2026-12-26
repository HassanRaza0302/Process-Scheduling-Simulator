import flet as ft

from frontend import theme as t
from frontend.workload import sample_workload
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

    processes = sample_workload()

    settings = {
        "algorithm": "FCFS",
        "quantum": 2,
        "priority_mode": "nonpreemptive",
        "aging_interval": 0,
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
        settings["playback_token"] = None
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
                priority_mode=settings["priority_mode"],
                aging_interval=settings["aging_interval"],
            )

        else:
            content = guide_view()

        workspace.controls = [content]

        page.update()

    change_view("simulator")


if __name__ == "__main__":
    ft.run(main)
