/*
 * readhex.c - Minimal Intel HEX reader for the WeAct HID Flash CLI.
 *
 * Supports the standard Intel HEX record types:
 *   00 Data
 *   01 End Of File
 *   02 Extended Segment Address  (address bits 4..19, i.e. <<4)
 *   03 Start Segment Address     (ignored)
 *   04 Extended Linear Address   (upper 16 bits of a 32-bit address)
 *   05 Start Linear Address      (ignored)
 *
 * Decoded data is placed contiguously at md->base[0]; md->offset records the
 * absolute address of that first byte and md->size_written the spanned size.
 */

#include <stdlib.h>
#include <string.h>

#include "readhex.h"

void memory_desc_init(struct memory_desc *md, unsigned char *base,
                      long offset, int size)
{
    md->base         = base;
    md->offset       = offset;
    md->size         = size;
    md->size_written = 0;
}

void memory_desc_store(struct memory_desc *md, long address,
                       unsigned char value)
{
    long index;

    /* First byte seen defines the base address when none was supplied. */
    if (md->offset < 0)
        md->offset = address;

    index = address - md->offset;

    /* Ignore anything that falls outside the destination buffer. */
    if (index < 0 || index >= md->size)
        return;

    md->base[index] = value;

    if (index + 1 > md->size_written)
        md->size_written = (int)(index + 1);
}

/* Convert one ASCII hex character to its value, or -1 if invalid. */
static int hex_nibble(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Read two hex chars from the line as one byte; advances *pos. */
static int read_byte(const char *line, int *pos, int *byte)
{
    int hi = hex_nibble(line[*pos]);
    int lo = hex_nibble(line[*pos + 1]);
    if (hi < 0 || lo < 0)
        return 0;
    *byte = (hi << 4) | lo;
    *pos += 2;
    return 1;
}

int read_hex(FILE *file, memory_store_fn store, struct memory_desc *md,
             int verbose)
{
    char line[1024];
    unsigned long upper = 0;   /* upper address bits from type 02/04 records */
    int line_no = 0;
    int saw_eof = 0;

    if (file == NULL || store == NULL || md == NULL)
        return 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        int pos = 0, i;
        int count, addr_hi, addr_lo, type;
        int sum = 0, byte;
        unsigned long address;

        line_no++;

        /* Skip leading whitespace, find the start-of-record ':' . */
        while (line[pos] == ' ' || line[pos] == '\t' ||
               line[pos] == '\r' || line[pos] == '\n')
            pos++;
        if (line[pos] == '\0')
            continue;               /* blank line */
        if (line[pos] != ':') {
            if (verbose)
                fprintf(stderr, "readhex: line %d: missing ':'\n", line_no);
            return 0;
        }
        pos++;

        if (!read_byte(line, &pos, &count)  ||
            !read_byte(line, &pos, &addr_hi) ||
            !read_byte(line, &pos, &addr_lo) ||
            !read_byte(line, &pos, &type)) {
            if (verbose)
                fprintf(stderr, "readhex: line %d: bad header\n", line_no);
            return 0;
        }
        sum += count + addr_hi + addr_lo + type;
        address = ((unsigned long)addr_hi << 8) | (unsigned long)addr_lo;

        switch (type) {
        case 0x00: { /* data */
            unsigned long base = (upper << 16) | address;
            for (i = 0; i < count; i++) {
                if (!read_byte(line, &pos, &byte)) {
                    if (verbose)
                        fprintf(stderr,
                                "readhex: line %d: short data record\n",
                                line_no);
                    return 0;
                }
                sum += byte;
                store(md, (long)(base + i), (unsigned char)byte);
            }
            break;
        }
        case 0x01: /* end of file */
            saw_eof = 1;
            break;
        case 0x02: /* extended segment address */
            if (!read_byte(line, &pos, &addr_hi) ||
                !read_byte(line, &pos, &addr_lo)) {
                if (verbose)
                    fprintf(stderr, "readhex: line %d: bad type 02\n",
                            line_no);
                return 0;
            }
            sum += addr_hi + addr_lo;
            upper = (((unsigned long)addr_hi << 8) | addr_lo) >> 12;
            break;
        case 0x04: /* extended linear address */
            if (!read_byte(line, &pos, &addr_hi) ||
                !read_byte(line, &pos, &addr_lo)) {
                if (verbose)
                    fprintf(stderr, "readhex: line %d: bad type 04\n",
                            line_no);
                return 0;
            }
            sum += addr_hi + addr_lo;
            upper = ((unsigned long)addr_hi << 8) | addr_lo;
            break;
        case 0x03: /* start segment address - skip data field */
        case 0x05: /* start linear address  - skip data field */
            for (i = 0; i < count; i++) {
                if (!read_byte(line, &pos, &byte)) {
                    if (verbose)
                        fprintf(stderr, "readhex: line %d: bad type %02X\n",
                                line_no, type);
                    return 0;
                }
                sum += byte;
            }
            break;
        default:
            if (verbose)
                fprintf(stderr, "readhex: line %d: unknown type %02X\n",
                        line_no, type);
            return 0;
        }

        /* Verify the record checksum (two's complement of byte sum). */
        if (!read_byte(line, &pos, &byte)) {
            if (verbose)
                fprintf(stderr, "readhex: line %d: missing checksum\n",
                        line_no);
            return 0;
        }
        if (((sum + byte) & 0xFF) != 0) {
            if (verbose)
                fprintf(stderr, "readhex: line %d: checksum error\n",
                        line_no);
            return 0;
        }

        if (saw_eof)
            break;
    }

    if (!saw_eof) {
        if (verbose)
            fprintf(stderr, "readhex: missing end-of-file record\n");
        return 0;
    }

    return 1;
}
