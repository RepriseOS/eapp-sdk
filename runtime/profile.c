/* SPDX-License-Identifier: MIT */
#include "eapp_profile.h"
#include "eapp_profile_abi.h"
#include <stddef.h>

#if defined(__arm__)
_Static_assert(sizeof(struct eapp_profile_block) == 20, "profile block");
#endif

static struct eapp_profile_block profile
#ifdef __ELF__
    __attribute__((section(".eapp_profile"), used))
#endif
    = {
    .tag = EAPP_PROFILE_TAG,
};

int eapp_profile_active(void)
{
    eapp_profile_probe report = profile.report;
    return report && report(NULL, 0, UINT32_MAX, 0, -1);
}

void eapp_profile_section(const char *name, uint32_t units)
{
    eapp_profile_probe report = profile.report;
    if (report && name && *name)
        report(name, units, UINT32_MAX, 0, -1);
}

void eapp_profile_location(uint32_t function, uint32_t offset, int32_t native)
{
    eapp_profile_probe report = profile.report;
    if (report && function != UINT32_MAX)
        report(NULL, 0, function, offset, native);
}
