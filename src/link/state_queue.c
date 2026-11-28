#include <zmk/nemu_link/state_queue.h>

#include <string.h>

static unsigned int slot(const struct nemu_link_state_queue *q, unsigned int i) {
    return (q->head + i) % NEMU_LINK_STATE_QUEUE_CAPACITY;
}

void nemu_link_state_queue_reset(struct nemu_link_state_queue *q) { memset(q, 0, sizeof(*q)); }

void nemu_link_state_queue_push(struct nemu_link_state_queue *q, struct nemu_link_link_keys keys,
                                uint64_t now_ms) {
    if (q->count && nemu_link_link_keys_equal(q->entries[slot(q, q->count - 1)].keys, keys)) {
        return;
    }
    if (q->count == NEMU_LINK_STATE_QUEUE_CAPACITY) {
        /* Merge into the newest state; the head (possibly in flight) stays. */
        q->count--;
        q->overflowed++;
        if (nemu_link_link_keys_equal(q->entries[slot(q, q->count - 1)].keys, keys)) {
            return;
        }
    }
    q->entries[slot(q, q->count)] = (struct nemu_link_state_queue_entry){
        .keys = keys, .queued_ms = now_ms, .gen = ++q->next_gen};
    q->count++;
    if (q->count > q->max_depth) {
        q->max_depth = q->count;
    }
}

const struct nemu_link_state_queue_entry *
nemu_link_state_queue_head(const struct nemu_link_state_queue *q) {
    return q->count ? &q->entries[q->head] : NULL;
}

static void drop_head(struct nemu_link_state_queue *q) {
    q->head = (q->head + 1) % NEMU_LINK_STATE_QUEUE_CAPACITY;
    q->count--;
}

bool nemu_link_state_queue_pop(struct nemu_link_state_queue *q, uint32_t gen) {
    if (!q->count || q->entries[q->head].gen != gen) {
        return false;
    }
    drop_head(q);
    return true;
}

unsigned int nemu_link_state_queue_expire(struct nemu_link_state_queue *q, uint64_t now_ms,
                                          uint32_t max_age_ms) {
    unsigned int dropped = 0;
    while (q->count > 1 && now_ms >= q->entries[q->head].queued_ms &&
           now_ms - q->entries[q->head].queued_ms >= max_age_ms) {
        drop_head(q);
        dropped++;
    }
    q->expired += dropped;
    return dropped;
}

unsigned int nemu_link_state_queue_clear(struct nemu_link_state_queue *q) {
    unsigned int dropped = q->count;
    q->cleared += dropped;
    q->head = 0;
    q->count = 0;
    return dropped;
}
