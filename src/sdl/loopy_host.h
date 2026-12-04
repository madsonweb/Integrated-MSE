#ifndef LOOPY_HOST_PROTOCOL_H
#define LOOPY_HOST_PROTOCOL_H

// Shared memory block between a front-end and LoopyMSE (--host). The same file is used on both sides.
// Plain C, header only. The front-end creates and removes the block, LoopyMSE opens it.
// LoopyMSE --host-api exits with LOOPY_HOST_API_EXIT.

#include <stdint.h>
#include <string.h>
#include <stdio.h>

// Define LOOPY_HOST_CONSTANTS_ONLY to skip the OS headers and mapping functions (raylib.h clashes with windows.h)
#ifndef LOOPY_HOST_CONSTANTS_ONLY
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#endif

#define LOOPY_HOST_MAGIC      0x504F4F4Cu      /* "LOOP" */
#define LOOPY_HOST_VERSION    1u
#define LOOPY_HOST_API_EXIT   43               /* --host-api exit code */
#define LOOPY_HOST_W          256
#define LOOPY_HOST_H          240
#define LOOPY_HOST_BEAT_TIMEOUT_MS 15000       /* no heartbeat for this long: LoopyMSE quits */

/* cmd bits */
#define LOOPY_HOST_CMD_PAUSE       1u               /* stop emulation and sound */
#define LOOPY_HOST_CMD_QUIT        2u               /* close the game */

/* emu_state */
#define LOOPY_HOST_EMU_STARTING    0u
#define LOOPY_HOST_EMU_RUNNING     1u               /* first picture published */
#define LOOPY_HOST_EMU_EXITED      2u

/* pad bits, same as Input::PadButton */
#define LOOPY_HOST_PAD_START       0x0002u
#define LOOPY_HOST_PAD_L1          0x0004u
#define LOOPY_HOST_PAD_R1          0x0008u
#define LOOPY_HOST_PAD_A           0x0010u
#define LOOPY_HOST_PAD_D           0x0020u
#define LOOPY_HOST_PAD_C           0x0040u
#define LOOPY_HOST_PAD_B           0x0080u
#define LOOPY_HOST_PAD_UP          0x0100u
#define LOOPY_HOST_PAD_DOWN        0x0200u
#define LOOPY_HOST_PAD_LEFT        0x0400u
#define LOOPY_HOST_PAD_RIGHT       0x0800u

typedef struct LoopyHostBlock {
    uint32_t magic;
    uint32_t version;
    uint32_t size;                 /* sizeof(LoopyHostBlock) */
    uint32_t reserved0;

    /* LoopyMSE -> front-end */
    uint32_t emu_state;
    uint32_t frame_seq;            /* seqlock: odd while writing */
    uint32_t frame_count;          /* frames published */
    uint32_t scanlines;            /* 224 or 240 */
    uint32_t background;           /* border color, ARGB1555 */
    uint32_t reserved1[3];

    /* front-end -> LoopyMSE */
    uint32_t cmd;                  /* LOOPY_HOST_CMD_* */
    uint32_t pad;                  /* LOOPY_HOST_PAD_* held */
    uint32_t mouse_buttons;        /* bit 0 left, bit 1 right */
    int32_t  mouse_dx_total;       /* running totals */
    int32_t  mouse_dy_total;
    uint32_t reset_serial;         /* +1 reboots */
    uint32_t screenshot_serial;    /* +1 takes a screenshot */
    uint32_t heartbeat;            /* +1 every frame */
    uint32_t reserved2[4];

    uint16_t frame[LOOPY_HOST_W * LOOPY_HOST_H];   /* ARGB1555 */
} LoopyHostBlock;

/* atomics */
static inline uint32_t loopy_ld(const uint32_t *p) {
#if defined(__GNUC__) || defined(__clang__)
    return __atomic_load_n(p, __ATOMIC_ACQUIRE);
#else
    return *(const volatile uint32_t *)p;
#endif
}
static inline void loopy_st(uint32_t *p, uint32_t v) {
#if defined(__GNUC__) || defined(__clang__)
    __atomic_store_n(p, v, __ATOMIC_RELEASE);
#else
    *(volatile uint32_t *)p = v;
#endif
}
static inline uint32_t loopy_add(uint32_t *p, uint32_t v) {
#if defined(__GNUC__) || defined(__clang__)
    return __atomic_add_fetch(p, v, __ATOMIC_ACQ_REL);
#else
    *(volatile uint32_t *)p += v;
    return *(volatile uint32_t *)p;
#endif
}

#ifndef LOOPY_HOST_CONSTANTS_ONLY
/* mapping */
typedef struct LoopyHostMap {
    LoopyHostBlock *blk;
    char name[64];
    int owner;                     /* 1 = created here */
#ifdef _WIN32
    HANDLE handle;
#endif
} LoopyHostMap;

/* OS form of the block name (macOS allows 31 characters at most) */
static inline void loopy_host_os_name(char *out, size_t cap, const char *name) {
#ifdef _WIN32
    snprintf(out, cap, "Local\\%s", name);
#else
    snprintf(out, cap, "/%s", name);
#endif
}

/* front-end: create and zero the block, 0 on success */
static inline int loopy_host_create(LoopyHostMap *m, const char *name) {
    memset(m, 0, sizeof(*m));
    m->owner = 1;
    loopy_host_os_name(m->name, sizeof(m->name), name);
#ifdef _WIN32
    m->handle = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)sizeof(LoopyHostBlock), m->name);
    if (!m->handle) return -1;
    m->blk = (LoopyHostBlock *)MapViewOfFile(m->handle, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LoopyHostBlock));
    if (!m->blk) { CloseHandle(m->handle); m->handle = NULL; return -1; }
#else
    shm_unlink(m->name);                                              /* leftover of a crashed run */
    int fd = shm_open(m->name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0) return -1;
    if (ftruncate(fd, (off_t)sizeof(LoopyHostBlock)) != 0) { close(fd); shm_unlink(m->name); return -1; }
    void *p = mmap(NULL, sizeof(LoopyHostBlock), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (p == MAP_FAILED) { shm_unlink(m->name); return -1; }
    m->blk = (LoopyHostBlock *)p;
#endif
    memset(m->blk, 0, sizeof(LoopyHostBlock));
    m->blk->magic = LOOPY_HOST_MAGIC;
    m->blk->version = LOOPY_HOST_VERSION;
    m->blk->size = (uint32_t)sizeof(LoopyHostBlock);
    m->blk->scanlines = 224;
    return 0;
}

/* LoopyMSE: open the block, 0 on success */
static inline int loopy_host_open(LoopyHostMap *m, const char *name) {
    memset(m, 0, sizeof(*m));
    m->owner = 0;
    loopy_host_os_name(m->name, sizeof(m->name), name);
#ifdef _WIN32
    m->handle = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, m->name);
    if (!m->handle) return -1;
    m->blk = (LoopyHostBlock *)MapViewOfFile(m->handle, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(LoopyHostBlock));
    if (!m->blk) { CloseHandle(m->handle); m->handle = NULL; return -1; }
#else
    int fd = shm_open(m->name, O_RDWR, 0600);
    if (fd < 0) return -1;
    void *p = mmap(NULL, sizeof(LoopyHostBlock), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (p == MAP_FAILED) return -1;
    m->blk = (LoopyHostBlock *)p;
#endif
    if (m->blk->magic != LOOPY_HOST_MAGIC || m->blk->version != LOOPY_HOST_VERSION || m->blk->size != sizeof(LoopyHostBlock)) {
#ifdef _WIN32
        UnmapViewOfFile(m->blk); CloseHandle(m->handle); m->handle = NULL;
#else
        munmap(m->blk, sizeof(LoopyHostBlock));
#endif
        m->blk = NULL;
        return -1;
    }
    return 0;
}

static inline void loopy_host_close(LoopyHostMap *m) {
    if (!m->blk) return;
#ifdef _WIN32
    UnmapViewOfFile(m->blk);
    if (m->handle) CloseHandle(m->handle);
    m->handle = NULL;
#else
    munmap(m->blk, sizeof(LoopyHostBlock));
    if (m->owner) shm_unlink(m->name);
#endif
    m->blk = NULL;
}

#endif /* LOOPY_HOST_CONSTANTS_ONLY */

/* LoopyMSE: publish a picture */
static inline void loopy_host_publish(LoopyHostBlock *b, const uint16_t *pixels, uint32_t scanlines, uint32_t background) {
    uint32_t s = b->frame_seq;
    loopy_st(&b->frame_seq, s + 1u);                     /* odd: writing */
#if defined(__GNUC__) || defined(__clang__)
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
    memcpy(b->frame, pixels, sizeof(b->frame));
    b->scanlines = scanlines;
    b->background = background;
    loopy_add(&b->frame_count, 1u);
    loopy_st(&b->frame_seq, s + 2u);                     /* even: done */
}

/* front-end: copy the newest picture, 1 if it is new, 0 if nothing new or the copy was torn */
static inline int loopy_host_read(LoopyHostBlock *b, uint16_t *dst, uint32_t *scanlines, uint32_t *last_count) {
    uint32_t s1 = loopy_ld(&b->frame_seq);
    if (s1 & 1u) return 0;
    uint32_t cnt = loopy_ld(&b->frame_count);
    if (last_count && cnt == *last_count) return 0;
    memcpy(dst, b->frame, sizeof(b->frame));
    uint32_t sl = b->scanlines;
#if defined(__GNUC__) || defined(__clang__)
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
    uint32_t s2 = loopy_ld(&b->frame_seq);
    if (s1 != s2) return 0;
    if (scanlines) *scanlines = sl;
    if (last_count) *last_count = cnt;
    return 1;
}

#endif /* LOOPY_HOST_PROTOCOL_H */
