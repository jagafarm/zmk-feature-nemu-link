#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>

#include <zmk/nemu_link/packet_stats.h>

static atomic_t tx_success;
static atomic_t tx_failure;
static atomic_t disconnects;
static struct k_spinlock rssi_lock;
static uint32_t rssi_samples;
static int64_t rssi_sum;
static int8_t rssi_min_dbm;
static int8_t rssi_max_dbm;
static bool have_rssi;

void nemu_link_packet_stats_tx(bool success) { atomic_inc(success ? &tx_success : &tx_failure); }

void nemu_link_packet_stats_rx(int8_t rssi_dbm) {
    k_spinlock_key_t key = k_spin_lock(&rssi_lock);
    if (!have_rssi) {
        rssi_min_dbm = rssi_dbm;
        rssi_max_dbm = rssi_dbm;
        have_rssi = true;
    } else {
        rssi_min_dbm = MIN(rssi_min_dbm, rssi_dbm);
        rssi_max_dbm = MAX(rssi_max_dbm, rssi_dbm);
    }
    rssi_sum += rssi_dbm;
    rssi_samples++;
    k_spin_unlock(&rssi_lock, key);
}

void nemu_link_packet_stats_disconnect(void) { atomic_inc(&disconnects); }

void nemu_link_packet_stats_snapshot(struct nemu_link_packet_stats *stats) {
    if (!stats) {
        return;
    }
    k_spinlock_key_t key = k_spin_lock(&rssi_lock);
    *stats = (struct nemu_link_packet_stats){
        .tx_success = atomic_get(&tx_success),
        .tx_failure = atomic_get(&tx_failure),
        .disconnects = atomic_get(&disconnects),
        .rssi_samples = rssi_samples,
        .rssi_sum = rssi_sum,
        .rssi_min_dbm = rssi_min_dbm,
        .rssi_max_dbm = rssi_max_dbm,
        .have_rssi = have_rssi,
    };
    k_spin_unlock(&rssi_lock, key);
}
