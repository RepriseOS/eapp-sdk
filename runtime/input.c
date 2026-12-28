/* SPDX-License-Identifier: MIT */
/* Adapted from game-sdk/runtime/input.c
 * (RepriseOS/repriseos@8fc840d) by lgreitis. */

#include "osos-2.0.5.h"
#include "platform.h"

/* A frame's motion can be this much, for a finger at 4 turns a second and a
 * position a few milliseconds old. More is a finger that landed elsewhere. */
#define POSITIONS_PER_SECOND (4 * WheelPositions)
#define EXTRA_POSITIONS 8
/* InputWheel_AccumulateMotion ignores about this much motion after a touch, so
 * a resting finger scrolls nothing. */
#define REST_POSITIONS 4

static int32_t last_position; /* In 96ths of a turn, anticlockwise; -1 is none. */
static int32_t rest;          /* The motion since the touch, while it is ignored. */
static uint8_t resting;

void eapp_input_start(void)
{
    last_position = -1;
}

static void start_touch(void)
{
    rest = 0;
    resting = 1;
}

/* Stores the clockwise motion from the last position to this one, the short
 * way. Returns 0 when the two do not tell it: at a touch, after a frame long
 * enough for half a turn and when the finger landed elsewhere. */
static int motion_to(int32_t position, uint32_t elapsed_ms, int32_t *out_delta)
{
    if (last_position < 0) {
        start_touch();
        return 0;
    }
    if (elapsed_ms >= (WheelPositions / 2 - EXTRA_POSITIONS) * 1000 / POSITIONS_PER_SECOND)
        return 0;
    int32_t limit = (int32_t)(elapsed_ms * POSITIONS_PER_SECOND / 1000) + EXTRA_POSITIONS;
    int32_t moved = last_position - position;
    if (moved > WheelPositions / 2)
        moved -= WheelPositions;
    else if (moved < -WheelPositions / 2)
        moved += WheelPositions;
    if (moved > limit || moved < -limit) {
        start_touch();
        return 0;
    }
    if (resting) {
        rest += moved;
        resting = rest > -REST_POSITIONS && rest < REST_POSITIONS;
        moved = resting ? 0 : rest > 0 ? rest - REST_POSITIONS : rest + REST_POSITIONS;
    }
    *out_delta = moved;
    return 1;
}

/* The host's UI and GameInput_ReadWheel take the motion from one counter, and
 * each gets what the other left. The position is there for both, so the motion
 * comes from it. Where it does not tell the motion, the counter's is used. */
struct eapp_wheel eapp_input_read_wheel(uint32_t elapsed_ms)
{
    int32_t delta = 0;
    uint32_t flags = 0;

    GameInput_ReadWheel(&delta, &flags);

    /* InputWheel_ConvertPosition spreads the positions over 256 and rounds
     * down. Rounding up gives them back. */
    int32_t position = -1;
    if (flags & WheelTouch_Down)
        position = (int32_t)(((flags & WheelTouch_PositionMask) * WheelPositions + 255) / 256);
    if (position >= 0 && !motion_to(position, elapsed_ms, &delta) && delta)
        resting = 0;
    last_position = position;

    return (struct eapp_wheel){
        .delta = delta,
        .position = flags & 0xff,
        .touched = (flags & WheelTouch_Down) != 0,
    };
}

int eapp_hold_locked(void)
{
    uint8_t locked = 0;
    uint32_t size = sizeof locked;
    return GameSettings_GetValue("HoldSwitch", &locked, &size) == 0 && locked != 0;
}
