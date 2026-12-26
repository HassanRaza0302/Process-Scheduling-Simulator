import flet as ft

from frontend import theme as t

from frontend.workload import (
    sample_workload,
    next_pid,
    save_process,
    remove_process,
)

from frontend.components.common import (
    text,
    caption,
    divider,
    process_label,
    action_button,
)


def process_editor(page, processes, on_change):

    root = ft.Column(spacing=10)
    editing_pid = None

    def input_field(label, value):
        return ft.TextField(
            label=label,
            value=str(value),
            expand=True,
            height=46,
            text_size=14,
            color=t.TEXT,
            border_color=t.BORDER,
            focused_border_color=t.ACCENT,
            bgcolor=t.SURFACE,
            border_radius=5,
        )

    pid = input_field("PID", next_pid(processes))
    arrival = input_field("Arrival", 0)
    burst = input_field("Burst", 1)
    priority = input_field("Priority", 1)

    feedback = text("", 12, t.ERROR)
    feedback.visible = False

    def show_error(message):
        feedback.value = str(message)
        feedback.visible = True
        page.update()

    def clear_form():
        nonlocal editing_pid

        editing_pid = None

        pid.value = str(next_pid(processes))
        arrival.value = "0"
        burst.value = "1"
        priority.value = "1"

        feedback.value = ""
        feedback.visible = False

    def save(e):
        try:
            save_process(
                processes,
                pid.value,
                arrival.value,
                burst.value,
                priority.value,
                editing_pid,
            )

            clear_form()
            build()
            on_change()

        except ValueError as error:
            show_error(error)

    def edit(process):
        nonlocal editing_pid

        editing_pid = process["pid"]

        pid.value = str(process["pid"])
        arrival.value = str(process["arrival"])
        burst.value = str(process["burst"])
        priority.value = str(process["priority"])

        feedback.visible = False

        build()
        page.update()

    def delete(process_id):
        try:
            remove_process(processes, process_id)
            clear_form()
            build()
            on_change()

        except ValueError as error:
            show_error(error)

    def cancel(e):
        clear_form()
        build()
        page.update()

    def clear_all(e):
        processes.clear()
        clear_form()
        build()
        on_change()

    def load_sample(e):
        processes[:] = sample_workload()
        clear_form()
        build()
        on_change()

    def icon_action(icon, color, callback, tooltip):
        return ft.IconButton(
            icon=icon,
            icon_color=color,
            icon_size=17,
            tooltip=tooltip,
            width=30,
            height=30,
            padding=3,
            on_click=callback,
        )

    def cell(value, width, header=False):
        return ft.Container(
            width=width,
            alignment=ft.Alignment.CENTER,
            content=text(
                value,
                12 if header else 13,
                t.SECONDARY if header else t.TEXT,
                mono=not header,
            ),
        )

    def process_row(process):
        selected = editing_pid == process["pid"]

        return ft.Container(
            bgcolor=t.ACCENT_DARK if selected else None,
            border_radius=4,
            padding=2,
            content=ft.Row(
                spacing=4,
                controls=[
                    ft.Container(
                        width=64,
                        content=process_label(process["pid"]),
                    ),
                    cell(process["arrival"], 48),
                    cell(process["burst"], 43),
                    cell(process["priority"], 48),
                    icon_action(
                        ft.Icons.EDIT_OUTLINED,
                        t.SECONDARY,
                        lambda e, p=process: edit(p),
                        "Edit process",
                    ),
                    icon_action(
                        ft.Icons.DELETE_OUTLINE,
                        t.ERROR,
                        lambda e, key=process["pid"]: delete(key),
                        "Remove process",
                    ),
                ],
            ),
        )

    def build():
        rows = [
            process_row(process)
            for process in processes
        ]

        if not rows:
            rows = [
                ft.Container(
                    padding=12,
                    content=caption("No processes added."),
                )
            ]

        header = ft.Row(
            spacing=4,
            controls=[
                cell("PID", 64, True),
                cell("Arrival", 48, True),
                cell("Burst", 43, True),
                cell("Priority", 48, True),
                cell("Actions", 64, True),
            ],
        )

        form_actions = [
            action_button(
                "Save changes" if editing_pid is not None
                else "Add process",
                ft.Icons.CHECK if editing_pid is not None
                else ft.Icons.ADD,
                save,
                primary=True,
            )
        ]

        if editing_pid is not None:
            form_actions.append(
                action_button(
                    "Cancel",
                    ft.Icons.CLOSE,
                    cancel,
                )
            )

        root.controls = [
            ft.Row(
                alignment=ft.MainAxisAlignment.SPACE_BETWEEN,
                controls=[
                    text(
                        f"Processes ({len(processes)})",
                        16,
                        t.TEXT,
                        True,
                    ),
                    ft.Row(
                        tight=True,
                        spacing=4,
                        controls=[
                            icon_action(
                                ft.Icons.REPLAY,
                                t.ACCENT,
                                load_sample,
                                "Load sample processes",
                            ),
                            icon_action(
                                ft.Icons.DELETE_SWEEP_OUTLINED,
                                t.ERROR,
                                clear_all,
                                "Clear all processes",
                            ),
                        ],
                    ),
                ],
            ),
            ft.Row(
                spacing=8,
                controls=[pid, arrival],
            ),
            ft.Row(
                spacing=8,
                controls=[burst, priority],
            ),
            ft.Row(
                spacing=8,
                controls=form_actions,
            ),
            feedback,
            divider(),
            header,
            ft.Column(
                height=155,
                spacing=1,
                scroll=ft.ScrollMode.AUTO,
                controls=rows,
            ),
        ]

    build()

    return root
