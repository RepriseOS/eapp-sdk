/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <string.h>
#include "../runtime/profile.c"

static unsigned reports;

static int receive(const char *name, uint32_t units, uint32_t function,
                   uint32_t offset, int32_t native)
{
    if (name)
        assert(!strcmp(name, "physics") && units == 17 && function == UINT32_MAX);
    else if (function != UINT32_MAX)
        assert(function == 4 && offset == 31 && native == -1);
    reports++;
    return 1;
}

int main(void)
{
    assert(!profile.report && !eapp_profile_active());
    eapp_profile_section("physics", 17);
    eapp_profile_location(4, 31, -1);
    assert(reports == 0);
    profile.report = receive;
    assert(eapp_profile_active());
    eapp_profile_section("physics", 17);
    eapp_profile_location(4, 31, -1);
    eapp_profile_section("", 42);
    eapp_profile_location(UINT32_MAX, 0, 0);
    assert(reports == 3);
    return 0;
}
