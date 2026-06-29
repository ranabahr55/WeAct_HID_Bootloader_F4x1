/*
 * readhex.h - Minimal Intel HEX reader for the WeAct HID Flash CLI.
 *
 * This file provides the small API that WeAct_HID_Flash_CLI.c expects from
 * the original (missing) `hex2bin` submodule:
 *
 *   - struct memory_desc      : describes the destination buffer
 *   - memory_desc_init()      : initialise the descriptor
 *   - memory_desc_store()     : store-callback used by read_hex()
 *   - read_hex()              : parse an Intel HEX file into the buffer
 *
 * Decoded bytes are written contiguously starting at base[0]; `offset` holds
 * the absolute flash address of that first byte and `size_written` holds the
 * number of bytes spanned (max_address - min_address + 1).
 */

#ifndef READHEX_H
#define READHEX_H

#include <stdio.h>

struct memory_desc {
    unsigned char *base;          /* destination buffer                     */
    long           offset;        /* absolute address of base[0] (-1=unset) */
    int            size;          /* capacity of base in bytes              */
    int            size_written;  /* number of bytes written                */
};

/* Callback invoked for every decoded byte. */
typedef void (*memory_store_fn)(struct memory_desc *md, long address,
                                unsigned char value);

/* Initialise a descriptor over `base` (capacity `size`). Pass offset = -1 to
 * let read_hex() derive the base address from the first data record. */
void memory_desc_init(struct memory_desc *md, unsigned char *base,
                      long offset, int size);

/* Default store callback: writes `value` at base[address - offset]. */
void memory_desc_store(struct memory_desc *md, long address,
                       unsigned char value);

/* Parse the Intel HEX stream in `file`, calling `store(md, addr, byte)` for
 * each decoded byte. `verbose` enables diagnostic output on error.
 * Returns 1 on success, 0 on failure. */
int read_hex(FILE *file, memory_store_fn store, struct memory_desc *md,
             int verbose);

#endif /* READHEX_H */
