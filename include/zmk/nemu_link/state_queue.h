#ifndef ZMK_NEMU_LINK_STATE_QUEUE_H
#define ZMK_NEMU_LINK_STATE_QUEUE_H

#include <stdbool.h>
#include <stdint.h>
#include <zmk/nemu_link/link_keys.h>

/* Ordered key snapshots that still have to reach the dongle. Every STATE is a
 * complete snapshot, so delivering them one by one in order reproduces each
 * press and release, including a tap that ended before the first try got
 * through. The last entry is always the current physical state. */
#define NEMU_LINK_STATE_QUEUE_CAPACITY 8

struct nemu_link_state_queue_entry {
    struct nemu_link_link_keys keys;
    uint64_t queued_ms;
    uint32_t gen;
};

struct nemu_link_state_queue {
    struct nemu_link_state_queue_entry entries[NEMU_LINK_STATE_QUEUE_CAPACITY];
    uint8_t head;
    uint8_t count;
    uint8_t max_depth;
    uint32_t next_gen;
    uint32_t overflowed; /* Intermediate snapshots merged away because the queue was full. */
    uint32_t expired;    /* Snapshots dropped after max_age_ms. */
    uint32_t cleared;    /* Snapshots dropped because the link left UP. */
};

void nemu_link_state_queue_reset(struct nemu_link_state_queue *q);
/* Append a physical snapshot. Equal to the tail: no-op. Full: the tail is
 * replaced, so the queue still ends with the current state. */
void nemu_link_state_queue_push(struct nemu_link_state_queue *q, struct nemu_link_link_keys keys,
                                uint64_t now_ms);
const struct nemu_link_state_queue_entry *
nemu_link_state_queue_head(const struct nemu_link_state_queue *q);
/* Drop the head only when it is still the entry with this generation. */
bool nemu_link_state_queue_pop(struct nemu_link_state_queue *q, uint32_t gen);
/* Drop entries older than max_age_ms, never the last (current) one. Returns the number dropped. */
unsigned int nemu_link_state_queue_expire(struct nemu_link_state_queue *q, uint64_t now_ms,
                                          uint32_t max_age_ms);
/* Drop everything (link no longer UP). Returns the number dropped. */
unsigned int nemu_link_state_queue_clear(struct nemu_link_state_queue *q);

#endif
