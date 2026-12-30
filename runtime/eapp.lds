/* SPDX-License-Identifier: MIT */
/* Adapted from game-sdk/runtime/game.lds
 * (RepriseOS/repriseos@8fc840d) by lgreitis. */

/* Apple's eApp host maps an image at GameImage_LoadAddress and loads at most
 * GameImage_MaxBytes; code, data and bss share it. The header comes first.
 * eapp.mk gives both as eapp_image_origin and eapp_image_bytes. */

ENTRY(eapp_start)

MEMORY
{
    image (rwx) : ORIGIN = eapp_image_origin, LENGTH = eapp_image_bytes
}

SECTIONS
{
    .eapp :
    {
        KEEP(*(.eapp))
    } > image

    /* The block of a REPRISE_ONLY image (eapp_reprise_abi.h); empty without. */
    .eapp_reprise :
    {
        KEEP(*(.eapp_reprise))
    } > image

    /* Present only when an app references a profiling call. */
    .eapp_profile :
    {
        KEEP(*(.eapp_profile))
    } > image

    /* The build id modules are checked against; empty without MODULES. */
    .note.gnu.build-id :
    {
        __eapp_build_id = .;
        KEEP(*(.note.gnu.build-id))
    } > image

    .text :
    {
        *(.text.startup)
        *(.text*)
        *(.rodata*)
    } > image

    .ARM.extab :
    {
        *(.ARM.extab*)
    } > image

    .ARM.exidx :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } > image

    .data :
    {
        *(.data*)
    } > image

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > image

    /* eapp_header_bytes is GameImageHeader_bytes, given by eapp.mk. */
    ASSERT(SIZEOF(.eapp) == eapp_header_bytes, "eapp header size")
    ASSERT(__bss_end <= ORIGIN(image) + LENGTH(image), "image and bss exceed 1 MiB")

    /DISCARD/ :
    {
        *(.comment)
        *(.ARM.attributes)
    }
}
