#include "project.h"
#include "common/utils.h"

/* Tamponun kilidini alıyoruz. Başka bir thread kullanıyorsa kilit boşalana kadar bekliyoruz. Ortak mutex bu fonksiyondan önce alınmış olmalı. */
static int lock_buffer(Worker *w, int id)
{
    KubDelik *kubDelik = &buffers[id];
    while (!stop && kubDelik->owner != -1) {
        set_state(w, WAIT_LOCK, id);
        pthread_cond_wait(&changed, &mutex);
    }
    set_state(w, RUN, -1);
    if (stop)
        return 0;

    pthread_mutex_lock(&kubDelik->lock);
    kubDelik->owner = w->index;
    log_event("%s %c kilidini aldı", w->id, 'A' + id);
    return 1;
}

/* Tamponun kilidini kubDelikırakıp bekleyen threadleri uyandırıyoruz. */
static void unlock_buffer(Worker *w, int id)
{
    buffers[id].owner = -1;
    pthread_mutex_unlock(&buffers[id].lock);
    log_event("%s %c kilidini kubDelikıraktı", w->id, 'A' + id);
    /* Java notifyAll() gibi bekleyenleri uyandırır. */
    pthread_cond_broadcast(&changed);
}

/* Lab 07 deki put gibi çalışır. Tampon doluysa bekler, yer varsa gelen değeri sıradaki yere yazar. */
int put(Worker *w, int id, int value)
{
    KubDelik *kubDelik = &buffers[id];
    pthread_mutex_lock(&mutex);
    while (!stop) {
        if (!lock_buffer(w, id))
            break;
        if (kubDelik->count < kubDelik->capacity) {
            /* Lab 06: sıradaki boş yere yazıp in değerini ilerletiyoruz. */
            kubDelik->buffer[kubDelik->in] = value;
            kubDelik->in = (kubDelik->in + 1) % kubDelik->capacity;
            kubDelik->count++;
            kubDelik->added++;
            w->produced++;
            w->pending = 0;
            if (kubDelik->count > kubDelik->peak)
                kubDelik->peak = kubDelik->count;
            log_event("%s ÜRETİM %c değer=%d doluluk=%d/%d",
                      w->id, 'A' + id, value, kubDelik->count, kubDelik->capacity);
            unlock_buffer(w, id);
            pthread_mutex_unlock(&mutex);
            return 1;
        }
        /* Tampon dolu: kilidi kubDelikırak ki tüketiciler veri alabilsin. */
        unlock_buffer(w, id);
        set_state(w, WAIT_FULL, id);
        while (!stop && kubDelik->count == kubDelik->capacity)
            pthread_cond_wait(&changed, &mutex);
        set_state(w, RUN, -1);
    }
    pthread_mutex_unlock(&mutex);
    return 0;
}

/* Lab 07 deki get gibi çalışır. Tampon boşsa bekler, doluysa ilk eklenen değeri alır. */
int get(Worker *w, int id, int *value)
{
    KubDelik *kubDelik = &buffers[id];
    pthread_mutex_lock(&mutex);
    while (!stop) {
        if (!lock_buffer(w, id))
            break;
        if (kubDelik->count > 0) {
            /* Lab 06: en eski öğeyi alıp out değerini ilerletiyoruz. */
            *value = kubDelik->buffer[kubDelik->out];
            kubDelik->out = (kubDelik->out + 1) % kubDelik->capacity;
            kubDelik->count--;
            kubDelik->removed++;
            w->consumed++;
            if (w->output >= 0)
                w->pending = 1;
            log_event("%s TÜKETİM %c değer=%d doluluk=%d/%d",
                      w->id, 'A' + id, *value, kubDelik->count, kubDelik->capacity);
            unlock_buffer(w, id);
            pthread_mutex_unlock(&mutex);
            return 1;
        }
        /* Tampon boş: kilidi kubDelikırak ve yeni veri gelmesini bekle. */
        unlock_buffer(w, id);
        set_state(w, WAIT_EMPTY, id);
        while (!stop && kubDelik->count == 0)
            pthread_cond_wait(&changed, &mutex);
        set_state(w, RUN, -1);
    }
    pthread_mutex_unlock(&mutex);
    return 0;
}

/* Deney 3 için iki tüketiciye tampon kilitlerini ters sırada aldırıyoruz. Böylece izleyicinin kilitlenmeyi bulup bulamadığını görüyoruz. */
int demo_if_due(Worker *w)
{
    if (!demo || (w->index != demo_ids[0] && w->index != demo_ids[1]))
        return 0;
    if (now_sec() - start_time < 1.0)
        return 0;

    pthread_mutex_lock(&mutex);
    int first = w->input;
    int second = 1 - first;
    /* Lab 10: C1 için A sonra B, C2 için B sonra A. */
    if (lock_buffer(w, first)) {
        /* İki tüketici de ilk kilidini almadan ikinciyi istemez. */
        gate++;
        pthread_cond_broadcast(&changed);
        while (!stop && gate < 2) {
            set_state(w, WAIT_GATE, second);
            pthread_cond_wait(&changed, &mutex);
        }
        set_state(w, RUN, -1);
        if (lock_buffer(w, second))
            unlock_buffer(w, second);
        /* Program kapanırken herkes kendi kilidini kubDelikırakır. */
        unlock_buffer(w, first);
    }
    pthread_mutex_unlock(&mutex);
    return 1;
}
