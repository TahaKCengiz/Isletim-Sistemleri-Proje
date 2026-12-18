#include "project.h"
#include "common/utils.h"
#include <assert.h>

/* Kilit bekleyen threadin hangi threadi beklediğine bakıyoruz. Takip ederken başladığımız threade geri dönersek deadlock vardır. */
static int find_cycle(void)
{
    for (int i = 0; i < worker_count; i++) {
        int current = i;
        for (int step = 0; step < worker_count; step++) {
            if (current < 0 || workers[current].state != WAIT_LOCK)
                break;
            current = buffers[workers[current].target].owner;
            if (current == i)
                return i;
        }
    }
    return -1;
}

/* Belirli aralıklarla threadlerin durumuna bakıp kilitlenme ve bloke olan threadleri loga yazıyoruz. */
void *monitor(void *arg)
{
    (void)arg;
    int previous = 0, stalled = 0, tick = 0;
    while (!stopping()) {
        pthread_mutex_lock(&mutex);
        if (stop) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        int cycle = find_cycle();
        if (cycle >= 0 && !previous) {
            deadlocks++;
            log_event("DEADLOCK: döngüsel mutex beklemesi tespit edildi");
            int current = cycle;
            do {
                Worker *w = &workers[current];
                int next = buffers[w->target].owner;
                log_event("DEADLOCK kenarı: %s -> %s (%c kilidi)",
                          w->id, workers[next].id, 'A' + w->target);
                current = next;
            } while (current != cycle);
        }
        previous = cycle >= 0;

        int lock = 0, empty = 0, full = 0, barrier_wait = 0, live = 0;
        int can_run = 0;
        for (int i = 0; i < worker_count; i++) {
            Worker *w = &workers[i];
            if (w->state == DONE)
                continue;
            live++;
            if (w->state == WAIT_LOCK) {
                lock++;
                if (buffers[w->target].owner == -1) can_run++;
            } else if (w->state == WAIT_EMPTY) {
                empty++;
                if (buffers[w->target].count > 0) can_run++;
            } else if (w->state == WAIT_FULL) {
                full++;
                if (buffers[w->target].count < buffers[w->target].capacity) can_run++;
            } else if (w->state == WAIT_GATE) {
                barrier_wait++;
                if (gate >= 2) can_run++;
            } else {
                can_run++;
            }
        }
        /* Dolu/boş beklemeleri tek başına deadlock sayılmaz. */
        int all_blocked = live > 0 && can_run == 0 && cycle < 0;
        if (all_blocked && !stalled) {
            stalls++;
            log_event("İLERLEME DURMASI: tüm canlı işçiler bloke");
        }
        stalled = all_blocked;
        if (tick++ % 10 == 0)
            log_event("İZLEYİCİ bloke=%d kilit=%d boş=%d dolu=%d deadlock=%s",
                      lock + empty + full + barrier_wait, lock, empty, full,
                      cycle >= 0 ? "evet" : "hayır");
        pthread_mutex_unlock(&mutex);
        sleep_ms(100);
    }
    return NULL;
}

/* Threadler bittikten sonra üretilen ve tüketilen sayılarını toplayıp deneyin performans sonuçlarını yazdırıyoruz. */
void summary(void)
{
    long long p = 0, c = 0, source = 0, sink = 0;
    long long pending = 0, remaining = 0, waits = 0;
    long long contention = 0, empty = 0, full = 0;
    double blocked = 0, longest = 0;
    double elapsed = end_time - start_time;

    write_line("\n=== SONUÇ ===\n");
    for (int i = 0; i < worker_count; i++) {
        Worker *w = &workers[i];
        p += w->produced;
        c += w->consumed;
        waits += w->waits;
        blocked += w->blocked;
        contention += w->contention;
        empty += w->empty_waits;
        full += w->full_waits;
        pending += w->pending;
        if (w->input < 0) source += w->produced;
        if (w->output < 0) sink += w->consumed;
        if (w->longest > longest) longest = w->longest;

        write_line("THREAD %s produced=%lld consumed=%lld waits=%lld blocked_s=%.6f "
                   "max_s=%.6f lock_waits=%lld empty_waits=%lld full_waits=%lld pending=%lld\n",
                   w->id, w->produced, w->consumed, w->waits, w->blocked,
                   w->longest, w->contention, w->empty_waits, w->full_waits, w->pending);
    }
    for (int i = 0; i < MAX_B; i++) {
        KubDelik *b = &buffers[i];
        if (b->capacity == 0)
            continue;
        remaining += b->count;
        assert(b->added == b->removed + (long long)b->count);
        write_line("BUFFER %c added=%lld removed=%lld remaining=%d peak=%d capacity=%d\n",
                   'A' + i, b->added, b->removed, b->count, b->peak, b->capacity);
    }
    assert(p == c + remaining);
    assert(source == sink + remaining + pending);
    double throughput = c / elapsed;
    double avg_wait = 0;
    if (waits > 0)
        avg_wait = blocked * 1000 / waits;

    write_line("METRICS seconds=%.6f produced=%lld consumed=%lld source=%lld sink=%lld "
               "remaining=%lld pending=%lld throughput=%.6f sink_rate=%.6f waits=%lld "
               "avg_wait_ms=%.6f blocked_s=%.6f avg_thread_blocked_s=%.6f max_block_s=%.6f "
               "contention=%lld empty=%lld full=%lld deadlocks=%lld deadlocks_per_min=%.6f stalls=%lld\n",
               elapsed, p, c, source, sink, remaining, pending, throughput, sink / elapsed,
               waits, avg_wait, blocked, blocked / worker_count, longest, contention, empty,
               full, deadlocks, deadlocks * 60 / elapsed, stalls);
    write_line("CHECK buffer_balance=OK item_balance=OK\n");
}

