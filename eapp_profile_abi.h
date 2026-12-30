/* SPDX-License-Identifier: MIT */
#ifndef EAPP_PROFILE_ABI_H
#define EAPP_PROFILE_ABI_H
#include <stdint.h>

/* Optional data after the header and any RepriseOS-only block. No new
 * imports or entry points. Only a host recognizing this tag sets report. */
#define EAPP_PROFILE_TAG "eApp.profile.v1"
typedef int (*eapp_profile_probe)(const char *name, uint32_t units, uint32_t function,
                                  uint32_t offset, int32_t native);
struct eapp_profile_block {
    char tag[16];
    eapp_profile_probe volatile report;
};

#endif
