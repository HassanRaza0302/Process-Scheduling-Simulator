"""Visual settings shared by the simulator interface."""

BACKGROUND = "#111418"
WORKSPACE = "#171B20"
SURFACE = "#1D232A"
HOVER = "#262E37"

BORDER = "#343D47"
DIVIDER = "#2B333D"
GRID = "#303943"

TEXT = "#E9EDF2"
SECONDARY = "#A9B5C2"
MUTED = "#919EAD"

ACCENT = "#63D7BC"
ACCENT_DARK = "#183A35"
ACCENT_TEXT = "#0C2420"

SUCCESS = "#75D4A6"
WARNING = "#EBC17A"
ERROR = "#F18D8D"
IDLE = "#485563"

PROCESS_COLORS = (
    "#77ACED",
    "#65CDB7",
    "#E9BD75",
    "#B7A0E9",
    "#E78D99",
    "#79CEDF",
    "#B6D487",
    "#E7A37B",
    "#97A8EB",
    "#D49BCD",
    "#8AD3A1",
    "#D9CB92",
)

QUEUE_COLORS = {
    0: "#65CDB7",
    1: "#77ACED",
    2: "#E9BD75",
}

STATE_COLORS = {
    "New": "#A9B5C2",
    "Ready": "#77ACED",
    "Running": "#65CDB7",
    "Waiting": "#E9BD75",
    "Terminated": "#A9B5C2",
}

ALGORITHM_NAMES = {
    "FCFS": "First Come First Served",
    "SJF": "Shortest Job First",
    "SRTN": "Shortest Remaining Time Next",
    "Priority": "Priority Scheduling",
    "RR": "Round Robin",
    "MLFQ": "Multilevel Feedback Queue",
}

MONO = "DejaVu Sans Mono"

TITLE_SIZE = 22
HEADING_SIZE = 17
BODY_SIZE = 14
LABEL_SIZE = 13
CAPTION_SIZE = 12

SMALL_GAP = 6
MEDIUM_GAP = 12
LARGE_GAP = 20

CONTROL_RADIUS = 5
PANEL_RADIUS = 6

SIDEBAR_WIDTH = 310
TOOLBAR_HEIGHT = 54


def process_color(pid):
    if pid == 0:
        return IDLE

    return PROCESS_COLORS[(pid - 1) % len(PROCESS_COLORS)]


def queue_color(level):
    return QUEUE_COLORS.get(level, MUTED)


def state_color(state):
    return STATE_COLORS.get(state, SECONDARY)
