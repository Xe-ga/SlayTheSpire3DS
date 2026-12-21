/* Хранилище с двумя слотами и восстановлением после сбоя записи.
 * Формат, порядок операций и границы гарантий описаны в README.md.
 *
 * Новая запись всегда идёт в слот, противоположный активному, поэтому
 * прерванная запись не затрагивает последнюю исправную версию. */
#include "store.h"
#include <string.h>

#define HEADER_SIZE 24u
#define CRC_SIZE 4u
#define MAX_DATA 1048576u
#define CHUNK 512u
#define FORMAT_VERSION 1u

/* CRC-32/ISO-HDLC, отражённый многочлен 0xEDB88320. */
static const uint32_t crc_table[256] = {
    0x00000000u, 0x77073096u, 0xee0e612cu, 0x990951bau, 0x076dc419u, 0x706af48fu,
    0xe963a535u, 0x9e6495a3u, 0x0edb8832u, 0x79dcb8a4u, 0xe0d5e91eu, 0x97d2d988u,
    0x09b64c2bu, 0x7eb17cbdu, 0xe7b82d07u, 0x90bf1d91u, 0x1db71064u, 0x6ab020f2u,
    0xf3b97148u, 0x84be41deu, 0x1adad47du, 0x6ddde4ebu, 0xf4d4b551u, 0x83d385c7u,
    0x136c9856u, 0x646ba8c0u, 0xfd62f97au, 0x8a65c9ecu, 0x14015c4fu, 0x63066cd9u,
    0xfa0f3d63u, 0x8d080df5u, 0x3b6e20c8u, 0x4c69105eu, 0xd56041e4u, 0xa2677172u,
    0x3c03e4d1u, 0x4b04d447u, 0xd20d85fdu, 0xa50ab56bu, 0x35b5a8fau, 0x42b2986cu,
    0xdbbbc9d6u, 0xacbcf940u, 0x32d86ce3u, 0x45df5c75u, 0xdcd60dcfu, 0xabd13d59u,
    0x26d930acu, 0x51de003au, 0xc8d75180u, 0xbfd06116u, 0x21b4f4b5u, 0x56b3c423u,
    0xcfba9599u, 0xb8bda50fu, 0x2802b89eu, 0x5f058808u, 0xc60cd9b2u, 0xb10be924u,
    0x2f6f7c87u, 0x58684c11u, 0xc1611dabu, 0xb6662d3du, 0x76dc4190u, 0x01db7106u,
    0x98d220bcu, 0xefd5102au, 0x71b18589u, 0x06b6b51fu, 0x9fbfe4a5u, 0xe8b8d433u,
    0x7807c9a2u, 0x0f00f934u, 0x9609a88eu, 0xe10e9818u, 0x7f6a0dbbu, 0x086d3d2du,
    0x91646c97u, 0xe6635c01u, 0x6b6b51f4u, 0x1c6c6162u, 0x856530d8u, 0xf262004eu,
    0x6c0695edu, 0x1b01a57bu, 0x8208f4c1u, 0xf50fc457u, 0x65b0d9c6u, 0x12b7e950u,
    0x8bbeb8eau, 0xfcb9887cu, 0x62dd1ddfu, 0x15da2d49u, 0x8cd37cf3u, 0xfbd44c65u,
    0x4db26158u, 0x3ab551ceu, 0xa3bc0074u, 0xd4bb30e2u, 0x4adfa541u, 0x3dd895d7u,
    0xa4d1c46du, 0xd3d6f4fbu, 0x4369e96au, 0x346ed9fcu, 0xad678846u, 0xda60b8d0u,
    0x44042d73u, 0x33031de5u, 0xaa0a4c5fu, 0xdd0d7cc9u, 0x5005713cu, 0x270241aau,
    0xbe0b1010u, 0xc90c2086u, 0x5768b525u, 0x206f85b3u, 0xb966d409u, 0xce61e49fu,
    0x5edef90eu, 0x29d9c998u, 0xb0d09822u, 0xc7d7a8b4u, 0x59b33d17u, 0x2eb40d81u,
    0xb7bd5c3bu, 0xc0ba6cadu, 0xedb88320u, 0x9abfb3b6u, 0x03b6e20cu, 0x74b1d29au,
    0xead54739u, 0x9dd277afu, 0x04db2615u, 0x73dc1683u, 0xe3630b12u, 0x94643b84u,
    0x0d6d6a3eu, 0x7a6a5aa8u, 0xe40ecf0bu, 0x9309ff9du, 0x0a00ae27u, 0x7d079eb1u,
    0xf00f9344u, 0x8708a3d2u, 0x1e01f268u, 0x6906c2feu, 0xf762575du, 0x806567cbu,
    0x196c3671u, 0x6e6b06e7u, 0xfed41b76u, 0x89d32be0u, 0x10da7a5au, 0x67dd4accu,
    0xf9b9df6fu, 0x8ebeeff9u, 0x17b7be43u, 0x60b08ed5u, 0xd6d6a3e8u, 0xa1d1937eu,
    0x38d8c2c4u, 0x4fdff252u, 0xd1bb67f1u, 0xa6bc5767u, 0x3fb506ddu, 0x48b2364bu,
    0xd80d2bdau, 0xaf0a1b4cu, 0x36034af6u, 0x41047a60u, 0xdf60efc3u, 0xa867df55u,
    0x316e8eefu, 0x4669be79u, 0xcb61b38cu, 0xbc66831au, 0x256fd2a0u, 0x5268e236u,
    0xcc0c7795u, 0xbb0b4703u, 0x220216b9u, 0x5505262fu, 0xc5ba3bbeu, 0xb2bd0b28u,
    0x2bb45a92u, 0x5cb36a04u, 0xc2d7ffa7u, 0xb5d0cf31u, 0x2cd99e8bu, 0x5bdeae1du,
    0x9b64c2b0u, 0xec63f226u, 0x756aa39cu, 0x026d930au, 0x9c0906a9u, 0xeb0e363fu,
    0x72076785u, 0x05005713u, 0x95bf4a82u, 0xe2b87a14u, 0x7bb12baeu, 0x0cb61b38u,
    0x92d28e9bu, 0xe5d5be0du, 0x7cdcefb7u, 0x0bdbdf21u, 0x86d3d2d4u, 0xf1d4e242u,
    0x68ddb3f8u, 0x1fda836eu, 0x81be16cdu, 0xf6b9265bu, 0x6fb077e1u, 0x18b74777u,
    0x88085ae6u, 0xff0f6a70u, 0x66063bcau, 0x11010b5cu, 0x8f659effu, 0xf862ae69u,
    0x616bffd3u, 0x166ccf45u, 0xa00ae278u, 0xd70dd2eeu, 0x4e048354u, 0x3903b3c2u,
    0xa7672661u, 0xd06016f7u, 0x4969474du, 0x3e6e77dbu, 0xaed16a4au, 0xd9d65adcu,
    0x40df0b66u, 0x37d83bf0u, 0xa9bcae53u, 0xdebb9ec5u, 0x47b2cf7fu, 0x30b5ffe9u,
    0xbdbdf21cu, 0xcabac28au, 0x53b39330u, 0x24b4a3a6u, 0xbad03605u, 0xcdd70693u,
    0x54de5729u, 0x23d967bfu, 0xb3667a2eu, 0xc4614ab8u, 0x5d681b02u, 0x2a6f2b94u,
    0xb40bbe37u, 0xc30c8ea1u, 0x5a05df1bu, 0x2d02ef8du,
};

/* crc — внутреннее состояние без начальной и конечной инверсии. */
static uint32_t crc_update(uint32_t crc, const void *src, size_t n)
{
    const unsigned char *p = (const unsigned char *)src;
    while (n--)
        crc = crc_table[(crc ^ *p++) & 0xFFu] ^ (crc >> 8);
    return crc;
}

uint32_t ps_crc32(const void *src, size_t n)
{
    return crc_update(0xFFFFFFFFu, src, n) ^ 0xFFFFFFFFu;
}

static uint32_t get32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)(v >> 8 & 0xFFu);
    p[2] = (unsigned char)(v >> 16 & 0xFFu);
    p[3] = (unsigned char)(v >> 24 & 0xFFu);
}

typedef enum { SLOT_ABSENT, SLOT_VALID, SLOT_CORRUPT, SLOT_VERSION, SLOT_IO } slot_state;

typedef struct {
    ps_info info;
    uint32_t header_crc; /* состояние CRC после заголовка, для второго прохода */
    uint32_t crc;        /* итоговая CRC слота */
} slot_t;

/* Читает данные слота порциями, продолжая состояние crc. Если dst не NULL,
 * данные попадают туда, иначе только в CRC. 0 при успехе. */
static int read_payload(const ps_io *io, unsigned slot, unsigned char *dst,
                        size_t bytes, uint32_t *crc)
{
    unsigned char buf[CHUNK];
    size_t done = 0;

    while (done < bytes) {
        size_t n = bytes - done < CHUNK ? bytes - done : CHUNK;
        unsigned char *to = dst ? dst + done : buf;
        if (io->read(io->ctx, slot, HEADER_SIZE + done, to, n) != 0)
            return -1;
        *crc = crc_update(*crc, to, n);
        done += n;
    }
    return 0;
}

/* Полная проверка слота. *s имеет смысл только при SLOT_VALID. */
static slot_state check_slot(const ps_io *io, unsigned slot, slot_t *s)
{
    unsigned char h[HEADER_SIZE], tail[CRC_SIZE];
    size_t size = 0, head;
    uint32_t bytes, crc;
    int r = io->size(io->ctx, slot, &size);

    if (r == 1)
        return SLOT_ABSENT;
    if (r != 0)
        return SLOT_IO;
    if (size == 0)
        return SLOT_CORRUPT;
    head = size < HEADER_SIZE ? size : HEADER_SIZE;
    if (io->read(io->ctx, slot, 0, h, head) != 0)
        return SLOT_IO;
    /* Версия важнее остальных полей: у будущего формата может быть другая
     * длина заголовка и другой предел размера. */
    if (head < 6 || memcmp(h, "PST1", 4) != 0)
        return SLOT_CORRUPT;
    if (((unsigned)h[4] | (unsigned)h[5] << 8) != FORMAT_VERSION)
        return SLOT_VERSION;
    if (size < HEADER_SIZE + CRC_SIZE || size > HEADER_SIZE + CRC_SIZE + MAX_DATA)
        return SLOT_CORRUPT;
    if (((unsigned)h[6] | (unsigned)h[7] << 8) != HEADER_SIZE)
        return SLOT_CORRUPT;
    s->info.generation = (uint64_t)get32(h + 8) | (uint64_t)get32(h + 12) << 32;
    s->info.schema = get32(h + 16);
    bytes = get32(h + 20);
    if (s->info.generation == 0 || s->info.schema == 0 || bytes > MAX_DATA ||
        bytes != size - HEADER_SIZE - CRC_SIZE)
        return SLOT_CORRUPT;
    s->info.bytes = bytes;
    s->info.slot = slot;

    s->header_crc = crc = crc_update(0xFFFFFFFFu, h, HEADER_SIZE);
    if (read_payload(io, slot, NULL, bytes, &crc) != 0 ||
        io->read(io->ctx, slot, HEADER_SIZE + (size_t)bytes, tail, CRC_SIZE) != 0)
        return SLOT_IO;
    s->crc = crc ^ 0xFFFFFFFFu;
    return s->crc == get32(tail) ? SLOT_VALID : SLOT_CORRUPT;
}

/* Проверяет оба слота и выбирает активный. */
static ps_status find_active(const ps_io *io, slot_t *best)
{
    slot_t second;
    slot_state a = check_slot(io, 0, best), b = check_slot(io, 1, &second);

    if (a == SLOT_IO || b == SLOT_IO)
        return PS_IO;
    if (a == SLOT_VERSION || b == SLOT_VERSION)
        return PS_VERSION;
    if (b == SLOT_VALID && (a != SLOT_VALID || second.info.generation > best->info.generation)) {
        *best = second;
        return PS_OK;
    }
    if (a == SLOT_VALID)
        return PS_OK;
    return a == SLOT_ABSENT && b == SLOT_ABSENT ? PS_EMPTY : PS_CORRUPT;
}

static int io_valid(const ps_io *io)
{
    return io && io->size && io->read && io->replace && io->append && io->sync;
}

static void clear_info(ps_info *out)
{
    out->generation = 0;
    out->schema = 0;
    out->bytes = 0;
    out->slot = 0;
}

ps_status ps_load(const ps_io *io, void *dst, size_t capacity, ps_info *out)
{
    slot_t s;
    ps_status st;
    uint32_t crc;

    if (!out)
        return PS_BAD;
    clear_info(out);
    if (!io_valid(io) || (!dst && capacity))
        return PS_BAD;
    st = find_active(io, &s);
    if (st != PS_OK)
        return st;
    if (s.info.bytes > capacity) {
        *out = s.info;
        return PS_SMALL;
    }
    /* Второй проход тоже сверяется с CRC: вызывающий не получит PS_OK вместе
     * с данными, которые прочитались иначе, чем при проверке. */
    crc = s.header_crc;
    if (read_payload(io, s.info.slot, (unsigned char *)dst, s.info.bytes, &crc) != 0 ||
        (crc ^ 0xFFFFFFFFu) != s.crc)
        return PS_IO;
    *out = s.info;
    return PS_OK;
}

/* Записывает слот целиком и возвращает CRC записанного. 0 при успехе. */
static int write_slot(const ps_io *io, const ps_info *info, const unsigned char *src, uint32_t *crc)
{
    unsigned char h[HEADER_SIZE], tail[CRC_SIZE];
    size_t done = 0;
    uint32_t c;

    memcpy(h, "PST1", 4);
    put32(h + 4, FORMAT_VERSION | (uint32_t)HEADER_SIZE << 16);
    put32(h + 8, (uint32_t)(info->generation & 0xFFFFFFFFu));
    put32(h + 12, (uint32_t)(info->generation >> 32));
    put32(h + 16, info->schema);
    put32(h + 20, (uint32_t)info->bytes);

    if (io->replace(io->ctx, info->slot) != 0 || io->append(io->ctx, info->slot, h, HEADER_SIZE) != 0)
        return -1;
    c = crc_update(0xFFFFFFFFu, h, HEADER_SIZE);
    while (done < info->bytes) {
        size_t n = info->bytes - done < CHUNK ? info->bytes - done : CHUNK;
        if (io->append(io->ctx, info->slot, src + done, n) != 0)
            return -1;
        c = crc_update(c, src + done, n);
        done += n;
    }
    *crc = c ^ 0xFFFFFFFFu;
    put32(tail, *crc);
    if (io->append(io->ctx, info->slot, tail, CRC_SIZE) != 0)
        return -1;
    return io->sync(io->ctx, info->slot) != 0 ? -1 : 0;
}

static ps_status save_impl(const ps_io *io, const void *src, size_t n, uint32_t schema, ps_info *out, int fixed)
{
    slot_t s;
    ps_info next;
    ps_status st;
    uint32_t crc;

    if (!out)
        return PS_BAD;
    clear_info(out);
    if (!io_valid(io) || (!src && n) || n > MAX_DATA || schema == 0)
        return PS_BAD;
    st = find_active(io, &s);
    if (st == PS_EMPTY) {
        next.generation = 1;
        next.slot = 0;
    } else if (st == PS_OK) {
        if (fixed && (s.info.schema != schema || s.info.bytes != n))
            return PS_VERSION;
        if (s.info.generation == UINT64_MAX)
            return PS_FULL;
        next.generation = s.info.generation + 1;
        next.slot = 1u - s.info.slot;
    } else {
        return st;
    }
    next.schema = schema;
    next.bytes = n;

    if (write_slot(io, &next, (const unsigned char *)src, &crc) != 0)
        return PS_IO;
    if (check_slot(io, next.slot, &s) != SLOT_VALID || s.crc != crc ||
        s.info.generation != next.generation || s.info.schema != schema || s.info.bytes != n)
        return PS_IO;
    *out = next;
    return PS_OK;
}

ps_status ps_save(const ps_io *io, const void *src, size_t n, uint32_t schema, ps_info *out)
{
    return save_impl(io, src, n, schema, out, 0);
}

ps_status ps_save_fixed(const ps_io *io, const void *src, size_t n, uint32_t schema, ps_info *out)
{
    return save_impl(io, src, n, schema, out, 1);
}
