"""Records the terminal demo as an animated SVG for the README.

Runs the real program in a pretend terminal and saves what it prints, with its timing.
Usage, from the project folder: python3 tools/record_demo.py
"""

import html
import os
import pty
import re
import select
import time

COMMAND = ["./build/tinyexchange", "demo"]
OUTPUT = "docs/demo.svg"
CLEAR = "\x1b[H\x1b[2J"
HOLD_LAST = 7.0  # seconds to stay on the final screen before starting over
COLORS = {"\x1b[32m": "g", "\x1b[31m": "r", "\x1b[1m": "b"}
LINE_HEIGHT = 20
MARGIN = 20


def record():
    """Returns (time, screen text) for each moment the screen changed, and the total time."""
    pid, terminal = pty.fork()
    if pid == 0:
        os.execv(COMMAND[0], COMMAND)

    start = time.monotonic()
    text = ""
    screens = []
    while True:
        ready, _, _ = select.select([terminal], [], [], 0.1)
        if ready:
            try:
                data = os.read(terminal, 65536)
            except OSError:  # how Linux reports that the program finished
                break
            if not data:
                break
            text += data.decode()
        elif text and (not screens or screens[-1][1] != text):
            # Nothing new for a moment, so this screen is complete.
            text = text.rsplit(CLEAR, 1)[-1]
            screens.append((time.monotonic() - start, text))
    length = time.monotonic() - start
    text = text.rsplit(CLEAR, 1)[-1]
    if screens[-1][1] != text:
        screens.append((length, text))
    _, status = os.waitpid(pid, 0)
    if status != 0:
        raise SystemExit("The demo failed, so nothing was saved.")
    return screens, length


def draw_screen(text):
    lines = []
    for number, line in enumerate(text.replace("\r", "").split("\n")):
        style = "p"
        for code, name in COLORS.items():
            if code in line:
                style = name
        line = re.sub(r"\x1b\[[0-9;]*m", "", line).rstrip()
        if line:
            y = MARGIN + LINE_HEIGHT * (number + 1)
            lines.append(f'<text class="{style}" x="{MARGIN}" y="{y}">{html.escape(line)}</text>')
    return "".join(lines)


def main():
    screens, length = record()
    total = length + HOLD_LAST
    height = 2 * MARGIN + LINE_HEIGHT * max(text.count("\n") + 1 for _, text in screens)

    rules, groups = [], []
    for i, (start, text) in enumerate(screens):
        begin = 0 if i == 0 else 100 * start / total
        end = 100 * screens[i + 1][0] / total if i + 1 < len(screens) else 100
        frames = f"{begin:.2f}%{{visibility:visible}}"
        if begin > 0:
            frames = "0%{visibility:hidden}" + frames
        if end < 100:
            frames += f"{end:.2f}%,100%{{visibility:hidden}}"
        rules.append(f"@keyframes s{i}{{{frames}}}#s{i}{{animation-name:s{i}}}")
        groups.append(f'<g id="s{i}">{draw_screen(text)}</g>')

    svg = f"""<svg xmlns="http://www.w3.org/2000/svg" width="640" height="{height}" viewBox="0 0 640 {height}" role="img" aria-label="Recording of the tinyexchange terminal demo">
<style>
text{{font:14px ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;white-space:pre;fill:#d4d7dd}}
.g{{fill:#6fcf8f}}.r{{fill:#f08a80}}.b{{fill:#fff;font-weight:bold}}
g{{visibility:hidden;animation:{total:.2f}s step-end infinite}}
{"".join(rules)}
@media (prefers-reduced-motion:reduce){{g{{animation:none!important}}#s{len(screens) - 1}{{visibility:visible}}}}
</style>
<rect width="640" height="{height}" rx="8" fill="#16181d"/>
{chr(10).join(groups)}
</svg>
"""
    with open(OUTPUT, "w") as file:
        file.write(svg)
    print(f"Saved {OUTPUT}: {len(screens)} screens, {length:.1f} seconds")


if __name__ == "__main__":
    main()
