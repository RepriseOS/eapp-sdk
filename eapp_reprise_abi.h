/* SPDX-License-Identifier: MIT */

/* What an image built with REPRISE_ONLY carries right after the eApp header,
 * and what the Homebrew extension points it to before the app starts. The
 * extension includes this file. */

#ifndef EAPP_REPRISE_ABI_H
#define EAPP_REPRISE_ABI_H

#include <stdint.h>

/* The newest version of the calls below. A version adds members to the end of
 * struct eapp_reprise_host and changes none. */
#define EAPP_REPRISE_VERSION 1

#define EAPP_REPRISE_TEXT "\nRUNS ONLY ON REPRISEOS\n"

struct eapp_reprise_host {
    uint32_t version; /* the version Homebrew offers */
};

struct eapp_reprise_block {
    char text[32];  /* EAPP_REPRISE_TEXT, then zeros */
    uint32_t needs; /* the version the app was built for */
    uint32_t host;  /* 0 in the file; Homebrew writes the address of its
                     * struct eapp_reprise_host */
};

_Static_assert(sizeof(struct eapp_reprise_block) == 40, "RepriseOS block");

#endif
