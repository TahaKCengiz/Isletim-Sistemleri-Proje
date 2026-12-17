#include "project.h"
#include "common/utils.h"
#include <stdarg.h>
#include <string.h>
KubDelik buffers[MAX_B];
Worker workers[MAX_W];
int worker_count, duration, stop, demo, demo_ids[2], gate;
double start_time, end_time;
long long deadlocks, stalls, next_value;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static FILE *log_file;

/* Verilen yazıyı hem ekrana hem de log dosyasına yazdırıyoruz. */
void write_line(const char *fmt, ...)
{
    char text[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    fputs(text, stdout);
    if (log_file) fputs(text, log_file);
}

/* Olayın kaçıncı saniyede olduğunu yazının başına ekliyoruz. */
void log_event(const char *fmt, ...)
{
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    write_line("[%8.3f] %s\n", now_sec() - start_time, text);
}

/* Thread bekliyor mu diye durumuna bakıyoruz. */
static int blocked_state(int s)
{
    return s == WAIT_LOCK || s == WAIT_EMPTY || s == WAIT_FULL || s == WAIT_GATE;
}
/* Thread durumunu değiştirirken bekleme süresini ve bekleme sayısını da hesaplıyoruz. Bu fonksiyona ortak mutex alınmışken geliyoruz. */
void set_state(Worker *w, int s, int target)
{
    if (w->state == s && w->target == target)
        return;
    double now = now_sec();
    if (blocked_state(w->state)) {
        double elapsed = now - w->wait_start;
        w->blocked += elapsed;
        if (elapsed > w->longest)
            w->longest = elapsed;
    }
    w->state = s;
    w->target = target;
    if (blocked_state(s)) {
        w->wait_start = now;
        w->waits++;
        if (s == WAIT_LOCK) w->contention++;
        if (s == WAIT_EMPTY) w->empty_waits++;
        if (s == WAIT_FULL) w->full_waits++;
        const char *reason = "bariyer";
        if (s == WAIT_LOCK) reason = "kilit";
        if (s == WAIT_EMPTY) reason = "boş";
        if (s == WAIT_FULL) reason = "dolu";
        log_event("%s BEKLEME %s %c", w->id, reason, 'A' + target);
    }
}
/* Programın süresi bitti mi diye stop değişkenini kontrol ediyoruz. */
int stopping(void)
{
    pthread_mutex_lock(&mutex);
    int s = stop;
    pthread_mutex_unlock(&mutex);
    return s;
}
/* Threadi verilen süre kadar uyutuyoruz. Program biterse uzun süre uyumaya devam etmesin diye arada stop kontrolü yapıyoruz. */
int pause_worker(int ms)
{
    /* Uzun gecikmeler kapanışı geciktirmesin diye en fazla 20 ms uyunur. */
    while (ms > 0) {
        if (stopping()) return 0;
        int part = ms;
        if (part > 20) part = 20;
        sleep_ms(part);
        ms -= part;
    }
    return !stopping();
}
/* Ayar dosyasını okuyoruz, tamponları hazırlıyoruz ve threadleri başlatıyoruz. Süre bitince join ile hepsinin bitmesini bekliyoruz. */
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Kullanım: %s configs/ornek.txt\n", argv[0]);
        return 1;
    }
    if (load_config(argv[1]) != 0)
        return 1;
    setvbuf(stdout, NULL, _IOLBF, 0);

    int result = 0, created = 0, initialized = 0;
    int ids[MAX_B];
    pthread_t observer;
    int monitored = 0;

    /* Diziler hazır; tanımlı tamponların kilitlerini başlat. */
    for (int i = 0; i < MAX_B; i++) {
        KubDelik *b = &buffers[i];
        if (b->capacity == 0)
            continue;
        b->owner = -1;
        if (pthread_mutex_init(&b->lock, NULL) != 0) {
            fprintf(stderr, "Tampon kilidi oluşturulamadı.\n");
            result = 1;
            goto cleanup;
        }
        ids[initialized++] = i;
    }

    /* Log dosyası sadece program çalıştırıldığında açılır. */
    log_file = fopen("log.txt", "w");
    if (!log_file) {
        perror("log.txt");
        result = 1;
        goto cleanup;
    }
    setvbuf(log_file, NULL, _IOLBF, 0);

    /* Önce bütün işçileri başlat, sonra ortak mutex'i bırak. */
    pthread_mutex_lock(&mutex);
    start_time = now_sec();
    log_event("BAŞLANGIÇ t=%d işçi=%d demo=%d", duration, worker_count, demo);
    for (int i = 0; i < worker_count; i++) {
        Worker *w = &workers[i];
        int error;
        /* Java start() yerine pthread_create kullanıyoruz. */
        if (w->input < 0)
            error = pthread_create(&w->thread, NULL, uretici_run, w);
        else
            error = pthread_create(&w->thread, NULL, tuketici_run, w);
        if (error) {
            fprintf(stderr, "pthread_create: %s\n", strerror(error));
            result = 1;
            break;
        }
        created++;
    }
    if (!result) {
        int error = pthread_create(&observer, NULL, monitor, NULL);
        if (error) {
            fprintf(stderr, "monitor: %s\n", strerror(error));
            result = 1;
        } else {
            monitored = 1;
        }
    }
    if (result) stop = 1;
    pthread_mutex_unlock(&mutex);

    if (!result) {
        while (now_sec() - start_time < duration)
            sleep_ms(10);
    }

    /* Süre doldu: bekleyenleri uyandır ve hepsi bitene kadar bekle. */
    pthread_mutex_lock(&mutex);
    end_time = now_sec();
    stop = 1;
    log_event("BİTİŞ: bekleyen işçiler uyandırılıyor");
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&mutex);
    /* Lab 08 deki join gibi her threadin bitmesini bekliyoruz. */
    for (int i = 0; i < created; i++)
        pthread_join(workers[i].thread, NULL);
    if (monitored)
        pthread_join(observer, NULL);
    if (!result)
        summary();

cleanup:
    if (log_file) fclose(log_file);
    for (int i = 0; i < initialized; i++) {
        KubDelik *b = &buffers[ids[i]];
        pthread_mutex_destroy(&b->lock);
    }
    pthread_cond_destroy(&changed);
    pthread_mutex_destroy(&mutex);
    return result;
}
