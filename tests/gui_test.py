import flet as ft

def main(page: ft.Page):
    page.title = "Process Scheduling Simulator"
    page.padding = 40

    page.add(
        ft.Text("Process Scheduling Simulator", size=30),
        ft.Text("Operating Systems Project", size=20),
        ft.Text("Hassan Raza — 233541"),
        ft.Text("Abdul Fatir — 243526"),
        ft.Text("Graphical interface is working.", color="green")
    )

ft.run(main)
