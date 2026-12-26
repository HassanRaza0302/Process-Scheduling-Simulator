import flet as ft

from frontend import theme as t
from frontend.components.common import (
    text,
    caption,
    divider,
    process_label,
)

from frontend.workload import (
    next_pid,
    save_process,
    remove_process,
    sample_workload,
)


def process_editor(page, processes, on_change):
    root = ft.Column(spacing=10)

    mode = "list"
    target = None
    locked = False

    def button(label, action, danger=False):
        return ft.Container(
            padding=7,
            border_radius=4,
            bgcolor=t.SURFACE,
            content=text(
                label,
                13,
                t.ERROR if danger else t.ACCENT,
                True,
            ),
            on_click=lambda e: action() if not locked else None,
        )

    def open_view(name, pid=None):
        nonlocal mode, target

        if locked:
            return

        mode = name
        target = pid

        render()
        page.update()

    def changed():
        nonlocal mode, target

        mode = "list"
        target = None

        render()
        on_change()

    def form():
        editing = mode == "edit"

        data = next(
            (p for p in processes if p["pid"] == target),
            {},
        )

        fields = [
            ft.TextField(
                label=label,
                value=str(data.get(key, default)),
                expand=True,
                height=46,
                text_size=14,
                color=t.TEXT,
                bgcolor=t.SURFACE,
                border_color=t.BORDER,
                focused_border_color=t.ACCENT,
                border_radius=5,
            )
            for label, key, default in [
                ("PID", "pid", next_pid(processes)),
                ("Arrival", "arrival", 0),
                ("Burst", "burst", 1),
                ("Priority", "priority", 1),
            ]
        ]

        error = text("", 12, t.ERROR)
        error.visible = False

        def save():
            try:
                save_process(
                    processes,
                    *(field.value for field in fields),
                    editing_pid=target,
                )

            except ValueError as exc:
                error.value = str(exc)
                error.visible = True
                page.update()
                return

            changed()

        return [
            text(
                f"Edit P{target}" if editing else "Add process",
                16,
                t.TEXT,
                True,
            ),
            ft.Row(
                controls=fields[:2],
                spacing=8,
            ),
            ft.Row(
                controls=fields[2:],
                spacing=8,
            ),
            error,
            ft.Row(
                controls=[
                    button(
                        "Save changes" if editing
                        else "Add process",
                        save,
                    ),
                    button(
                        "Cancel",
                        lambda: open_view(
                            "manage" if editing else "list"
                        ),
                    ),
                ],
            ),
        ]

    def confirmation():
        labels = {
            "delete": (
                f"Delete P{target}?",
                "Delete",
            ),
            "clear": (
                "Clear all processes?",
                "Clear all",
            ),
            "sample": (
                "Replace this workload with the sample?",
                "Replace",
            ),
        }

        question, label = labels[mode]

        def confirm():
            if mode == "delete":
                remove_process(processes, target)

            elif mode == "clear":
                processes.clear()

            elif mode == "sample":
                processes[:] = sample_workload()

            changed()

        return [
            text(question, 16, t.TEXT, True),
            caption(
                "This will reset the current simulation."
            ),
            ft.Row(
                controls=[
                    button(
                        "Cancel",
                        lambda: open_view("manage"),
                    ),
                    button(label, confirm, True),
                ],
            ),
        ]

    def icon(symbol, color, name, pid):
        return ft.IconButton(
            icon=symbol,
            icon_color=color,
            icon_size=17,
            width=30,
            height=30,
            padding=3,
            tooltip=f"{name.title()} P{pid}",
            on_click=lambda e: open_view(name, pid),
        )

    def table_row(process, manage):
        header = process is None
        cells = []

        columns = [
            ("pid", "PID"),
            ("arrival", "Arrival"),
            ("burst", "Burst"),
            ("priority", "Priority"),
        ]

        for key, title in columns:
            if header:
                content = caption(title)

            elif key == "pid":
                content = process_label(process[key])

            else:
                content = text(
                    process[key],
                    13,
                    mono=True,
                )

            cells.append(
                ft.Container(
                    expand=True,
                    alignment=(
                        ft.Alignment.CENTER_LEFT
                        if key == "pid"
                        else ft.Alignment.CENTER
                    ),
                    content=content,
                )
            )

        if manage:
            if header:
                actions = caption("Actions")
            else:
                actions = ft.Row(
                    spacing=0,
                    controls=[
                        icon(
                            ft.Icons.EDIT_OUTLINED,
                            t.SECONDARY,
                            "edit",
                            process["pid"],
                        ),
                        icon(
                            ft.Icons.DELETE_OUTLINE,
                            t.ERROR,
                            "delete",
                            process["pid"],
                        ),
                    ],
                )

            cells.append(
                ft.Container(
                    width=62,
                    content=actions,
                )
            )

        return ft.Container(
            height=22 if header else 32,
            content=ft.Row(
                spacing=2,
                controls=cells,
            ),
        )

    def render():
        if mode in ("add", "edit"):
            root.controls = form()
            return

        if mode in ("delete", "clear", "sample"):
            root.controls = confirmation()
            return

        manage = mode == "manage"

        title = (
            "Edit processes"
            if manage
            else f"Processes ({len(processes)})"
        )

        controls = [
            text(title, 15, t.TEXT, True),
            ft.Container(expand=True),
        ]

        if locked:
            controls.append(
                caption("Playback active")
            )

        elif manage:
            controls.append(
                button(
                    "Done",
                    lambda: open_view("list"),
                )
            )

        else:
            controls.extend([
                button(
                    "+ Add",
                    lambda: open_view("add"),
                ),
                button(
                    "Edit list",
                    lambda: open_view("manage"),
                ),
            ])

        rows = [
            table_row(process, manage)
            for process in processes
        ]

        root.controls = [
            ft.Row(
                spacing=5,
                controls=controls,
            ),
            divider(),
            table_row(None, manage),
            ft.Column(
                height=170,
                spacing=1,
                scroll=ft.ScrollMode.AUTO,
                controls=rows or [
                    caption("No processes yet. Select + Add.")
                ],
            ),
        ]

        if manage:
            root.controls.append(
                ft.Row(
                    controls=[
                        button(
                            "Load sample",
                            lambda: open_view("sample"),
                        ),
                        button(
                            "Clear all",
                            lambda: open_view("clear"),
                            True,
                        ),
                    ],
                )
            )

    def set_locked(value):
        nonlocal locked, mode, target

        if locked != value:
            locked = value
            mode = "list"
            target = None
            render()

    render()

    return root, set_locked, lambda: mode != "list"
