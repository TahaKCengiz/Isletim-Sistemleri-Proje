#ifndef PROJECT_H
#define PROJECT_H

#include <pthread.h>
#include <stdio.h>

#define MAX_B 26
#define MAX_W 128
#define ID_LEN 16
#define MAX_CAP 100000

/* Lab 07 deki kubDelik sınıfının C karşılığı.
   Tek sayı yerine Lab 06 daki gibi bir dizi kullanıyoruz. */
typedef struct {
    int buffer[MAX_CAP];
    int capacity; // Tamponun alabileceği en fazla sayı
    int in;       // Sonraki yazılacak yer
    int out;      // Sonraki okunacak yer
    int count;    // Şu an tampondaki öğe sayısı
    int owner, peak;
    long long added, removed;
    pthread_mutex_t lock;
} KubDelik;

/* Thread'in hangi nedenle beklediğini gösteren durumlar. */
enum { RUN, WAIT_LOCK, WAIT_EMPTY, WAIT_FULL, WAIT_GATE, DONE };

typedef struct {
    char id[ID_LEN];
    int input, output; // Giriş ve çıkış tamponları (-1 ise yok)
    int ms, index;     // Bekleme süresi ve threadin dizideki sırası
    int state, target;
    double wait_start, blocked, longest;
    long long waits, contention, empty_waits, full_waits;
    long long produced, consumed, pending;
    pthread_t thread;
} Worker;

/* Lab 08'deki sharedData gibi ortak değişkenler. */
extern KubDelik buffers[MAX_B];
extern Worker workers[MAX_W];
extern int worker_count, duration, stop, demo, demo_ids[2], gate;
extern double start_time, end_time;
extern long long deadlocks, stalls, next_value;
extern pthread_mutex_t mutex;
extern pthread_cond_t changed;

int load_config(const char *path);
void log_event(const char *fmt, ...);
void write_line(const char *fmt, ...);
void set_state(Worker *w, int state, int target);
int stopping(void);
int pause_worker(int ms);
int put(Worker *w, int b, int value);
int get(Worker *w, int b, int *value);
int demo_if_due(Worker *w);
void *uretici_run(void *arg);
void *tuketici_run(void *arg);
void *monitor(void *arg);
void summary(void);
#endif
