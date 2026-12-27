/* SPDX-License-Identifier: MIT */

/* Calls that need RepriseOS. Apple's own eApp host does not have them, so an
 * app that includes this file sets REPRISE_ONLY := yes in its Makefile. Its
 * image and package then say that it runs only on RepriseOS, and it does not
 * start without them (docs/reprise.md). */

#ifndef EAPP_REPRISE_H
#define EAPP_REPRISE_H

#ifndef EAPP_REPRISE_ONLY
#error "eapp_reprise.h: these calls run only on RepriseOS; set REPRISE_ONLY := yes in the Makefile"
#endif

#include "eapp_reprise_abi.h"

/* The version of these calls the installed Homebrew extension offers, at
 * least the one the app was built for. */
uint32_t eapp_reprise_version(void);

#endif
