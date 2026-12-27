/* SPDX-License-Identifier: MIT */

/* Linked with REPRISE_ONLY: the block Homebrew fills, and what the app shows
 * in place of itself when nobody did. */

#include "eapp.h"
#include "eapp_draw.h"
#include "eapp_reprise.h"
#include "reprise.h"

struct eapp_reprise_block eapp_reprise_block
    __attribute__((section(".eapp_reprise"), used)) = {
        .text = EAPP_REPRISE_TEXT,
        .needs = EAPP_REPRISE_VERSION,
};

static const struct eapp_reprise_host *host(void)
{
    return (const struct eapp_reprise_host *)(uintptr_t)eapp_reprise_block.host;
}

uint32_t eapp_reprise_version(void)
{
    return host()->version;
}

static void quit(const struct eapp_input_event *event)
{
    if (event->type == EAPP_INPUT_PRESS && event->button != EAPP_BUTTON_WHEEL)
        eapp_request_exit();
}

static void show(const struct eapp_frame *frame)
{
    eapp_clear(&frame->framebuffer, 0);
    eapp_draw_text_wrapped(&frame->framebuffer, 16, 88, EAPP_SCREEN_WIDTH - 32, 24,
                           host() ? "Update the Homebrew extension to open this app."
                                  : "This app runs only on RepriseOS.",
                           0xffff, 2);
}

static const struct eapp message = {
    .input = quit, .frame = show, .handles_music_buttons = 1};

const struct eapp *eapp_reprise_start(const struct eapp *app)
{
    return host() && host()->version >= eapp_reprise_block.needs ? app : &message;
}
