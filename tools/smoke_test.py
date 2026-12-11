"""Headless smoke test: boots the ROM in PyBoy, drives input, saves screenshots.

Usage: python tools/smoke_test.py build/gbsystem1.gb out_dir
Requires: pip install pyboy pillow
"""
import os
import sys

from pyboy import PyBoy

rom, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
pb = PyBoy(rom, window="null", sound_emulated=False)
pb.set_emulation_speed(0)


def tick(n=1):
    pb.tick(n, True)


def shot(name):
    tick(20)
    pb.screen.image.convert("RGB").resize((480, 432), 0).save(f"{out}/{name}.png")


def press(btn, frames=4, after=20):
    pb.button_press(btn)
    tick(frames)
    pb.button_release(btn)
    tick(after)


def hold(btn):
    pb.button_press(btn)


def release(btn):
    pb.button_release(btn)


def pointer():
    spr = pb.get_sprite(0)
    return spr.x, spr.y  # PyBoy reports screen coordinates (OAM - 8 / - 16)


def move_to(x, y):
    """Closed-loop pointer movement using the cursor sprite position."""
    for _ in range(400):
        px, py = pointer()
        if (px, py) == (x, y):
            return
        btns = []
        if px < x:
            btns.append("right")
        elif px > x:
            btns.append("left")
        if py < y:
            btns.append("down")
        elif py > y:
            btns.append("up")
        for b in btns:
            pb.button_press(b)
        tick(1)
        for b in btns:
            pb.button_release(b)
        tick(1)
    raise RuntimeError(f"pointer stuck at {pointer()} heading to {(x, y)}")


def click(x, y):
    move_to(x, y)
    press("a", 3, 4)


tick(60)
shot("01_boot_icon")
tick(110)
shot("02_welcome")
tick(160)
shot("03_desktop")

# Open the Special menu with Start + right x4, highlight an item
press("start")
for _ in range(4):
    press("right")
press("down")
shot("04_special_menu")
press("b")

# Double-click the Read Me icon in the GB Disk window
# GB Disk window at tiles (1,2): content origin (2,3); Read Me in slot 1 at (10,0) -> tile (12,3)
click(100, 28)
tick(3)
press("a", 3, 3)
tick(10)
shot("05_readme")

# Drag the Read Me window by its title bar (window at (1,3), title row y=24..31)
move_to(40, 27)
hold("a")
tick(2)
move_to(40, 75)
release("a")
tick(8)
shot("06_dragged_window")

# Select -> next window
press("select")
shot("07_select_cycles")

# About box from the system menu
press("start")
press("a")
tick(5)
shot("08_about")
press("a")

tick(10)

# Close Read Me (now behind) by bringing GB Disk to front, then drag Read Me icon to the Trash
press("select")
move_to(100, 28)
hold("a")
tick(2)
move_to(132, 118)
shot("09_dragging_icon")
release("a")
tick(10)
shot("10_trash_full")

# View > by Name on the GB Disk window
press("start")
press("right"); press("right"); press("right")
press("down")
shot("11_view_menu")
press("a")
shot("12_list_view")
pb.stop(save=False)
print("ok")
