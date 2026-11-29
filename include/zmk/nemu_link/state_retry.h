#ifndef ZMK_NEMU_LINK_STATE_RETRY_H
#define ZMK_NEMU_LINK_STATE_RETRY_H

#include <stdint.h>

/* Send interval of a peripheral that is UP, after `fails` consecutive key STATE
 * sends were not delivered. A failed send already holds the air for every
 * hardware and delivery retry, so a fixed fast resend lets a connected half
 * keep the channel busy while the other half tries to handshake.
 *
 * 0 fails, or more than max_retries: heartbeat_ms (no accelerated retry, the
 * behaviour before STATE_RETRY). Otherwise retry n waits probe_ms * 2^(n-1),
 * never more than heartbeat_ms, plus up to half of that step as jitter. The
 * jitter mixes the peripheral ID with the failed frame's id, so two halves that
 * failed together do not resend together. */
static inline uint32_t nemu_link_state_retry_interval_ms(uint32_t fails, uint32_t max_retries,
                                                         uint32_t probe_ms, uint32_t heartbeat_ms,
                                                         uint32_t peripheral_id, uint32_t salt) {
    if (!fails || fails > max_retries || probe_ms >= heartbeat_ms) {
        return heartbeat_ms;
    }
    uint32_t step = heartbeat_ms;
    if (fails - 1U < 16U && (probe_ms << (fails - 1U)) < heartbeat_ms) {
        step = probe_ms << (fails - 1U);
    }
    uint32_t x = salt * 0x9E3779B1U ^ (peripheral_id + 1U) * 0x85EBCA77U ^ fails * 0xC2B2AE3DU;
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    x *= 0x846CA68BU;
    x ^= x >> 16;
    uint32_t interval = step + x % (step / 2U + 1U);
    return interval < heartbeat_ms ? interval : heartbeat_ms;
}

#endif
