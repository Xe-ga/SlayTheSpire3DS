#ifndef PORTABLE_STORE_H
#define PORTABLE_STORE_H
#include <stddef.h>
#include <stdint.h>
typedef enum { PS_OK, PS_EMPTY, PS_CORRUPT, PS_IO, PS_VERSION, PS_SMALL, PS_BAD, PS_FULL } ps_status;
/* Operations return 0 on success, -1 on failure. size also returns 1 if absent.
   replace truncates one slot. read and append are exact on success. */
typedef struct {
    void *ctx;
    int (*size)(void *, unsigned slot, size_t *bytes);
    int (*read)(void *, unsigned slot, size_t offset, void *dst, size_t bytes);
    int (*replace)(void *, unsigned slot);
    int (*append)(void *, unsigned slot, const void *src, size_t bytes);
    int (*sync)(void *, unsigned slot);
} ps_io;
typedef struct { uint64_t generation; uint32_t schema; size_t bytes; unsigned slot; } ps_info;
uint32_t ps_crc32(const void *src, size_t n);
ps_status ps_load(const ps_io *io, void *dst, size_t capacity, ps_info *out);
ps_status ps_save(const ps_io *io, const void *src, size_t n, uint32_t schema, ps_info *out);
/* Reject a different active schema or payload length before opening the writer. */
ps_status ps_save_fixed(const ps_io *io, const void *src, size_t n, uint32_t schema, ps_info *out);
#endif
