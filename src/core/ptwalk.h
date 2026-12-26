/* SPDX-License-Identifier: GPL-3.0-only
 * DMAP physical write, ported from ps5debug-NG (see ptwalk.c). */
#pragma once
#include <stdint.h>

#define PTWALK_OK              0
#define PTWALK_RESOLVE_FAILED  1
#define PTWALK_COPY_FAILED     2
#define PTWALK_VERIFY_FAILED   3
#define PTWALK_RO_REFUSED      4

/* Read len bytes from process pid at virtual address va into dst, through the
 * kernel direct map. Returns PTWALK_OK on success, or an error code. */
int ptwalk_read(uint32_t pid, uint64_t va, void *dst, uint64_t len);

/* Write len bytes of src into process pid at virtual address va, through the
 * kernel direct map. Returns PTWALK_OK on success (bytes verified in physical
 * memory), or one of the PTWALK_* error codes. */
int ptwalk_write(uint32_t pid, uint64_t va, const void *src, uint64_t len);

/* Same as ptwalk_write, but REFUSES any page whose hardware leaf PTE does not
 * have PTW_PTE_RW (bit 1) set. Prevents DMAP writes into untouched read-only
 * COW / global shared zero pages in anonymous .bss regions. */
int ptwalk_write_rw_only(uint32_t pid, uint64_t va, const void *src, uint64_t len);

/* Read-only check: returns 1 iff the leaf PTE for va has PRESENT and RW set. */
int ptwalk_is_writable_pte(uint32_t pid, uint64_t va);
