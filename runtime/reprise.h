/* SPDX-License-Identifier: MIT */

#ifndef EAPP_RUNTIME_REPRISE_H
#define EAPP_RUNTIME_REPRISE_H

#include "eapp.h"

/* `app` when Homebrew offers what the image needs, else an app that says so. */
const struct eapp *eapp_reprise_start(const struct eapp *app);

#endif
