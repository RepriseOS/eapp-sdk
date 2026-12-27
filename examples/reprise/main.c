/* SPDX-License-Identifier: MIT */

/* An app that needs RepriseOS: the version of the calls Homebrew offers. */

#include "eapp.h"
#include "eapp_draw.h"
#include "eapp_reprise.h"

static void input(const struct eapp_input_event *event)
{
    if (event->button == EAPP_BUTTON_MENU && event->type == EAPP_INPUT_PRESS)
        eapp_request_exit();
}

static void frame(const struct eapp_frame *frame)
{
    char text[48];
    eapp_format(text, sizeof text, "RepriseOS calls: version %u",
                (unsigned)eapp_reprise_version());
    eapp_clear(&frame->framebuffer, 0);
    eapp_draw_text(&frame->framebuffer, 16, 112, text, 0xffff, 1);
}

const struct eapp eapp_application = {.input = input, .frame = frame};
