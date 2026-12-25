#!/usr/bin/env python3
"""Verify that clicks on HUD windows land on the window under the pointer in the tiles build."""
import time

import playtest
from tiles import frame_rgb, require

LIMBS_BUTTON = (930, 37)
LIMBS_BODY = (715, 100, 960, 200)


def region(frame, box):
    width, _, pixels = frame
    x0, y0, x1, y1 = box
    return [pixels[3 * (y * width + x0):3 * (y * width + x1)] for y in range(y0, y1)]


def main():
    handle = playtest.start_scenario("fork_features", mode="tiles", seed="pointer")
    run = handle.tiles
    try:
        time.sleep(6)
        run.x11.focus_local(run.window_id, *LIMBS_BUTTON)
        time.sleep(1)
        before = frame_rgb(run.capture())
        run.click(1)
        run.x11.focus_local(run.window_id, LIMBS_BUTTON[0] + 2, LIMBS_BUTTON[1])
        time.sleep(1)
        after = frame_rgb(run.capture())
        require(region(before, LIMBS_BODY) != region(after, LIMBS_BODY),
                "clicking the Limbs [-] button must collapse the Limbs window")
    finally:
        handle.close()
    print("pointer_tiles: passed")


if __name__ == "__main__":
    main()
