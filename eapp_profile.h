/* SPDX-License-Identifier: MIT */
#ifndef EAPP_PROFILE_H
#define EAPP_PROFILE_H
#include <stdint.h>

/* Markers are ignored when no recorder is active. */
int eapp_profile_active(void);
void eapp_profile_section(const char *name, uint32_t units);
void eapp_profile_location(uint32_t function, uint32_t offset, int32_t native);

#endif
