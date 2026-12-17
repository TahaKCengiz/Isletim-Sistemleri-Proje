#include "project.h"
#include <limits.h>

/* Lab 07 deki tuketici sınıfının run metodu gibi çalışır. get ile sayı alıp verilen süre kadar bekler. Çıkış tamponu varsa işlediği sayıyı oraya koyar. */
void *tuketici_run(void *arg)
{
    Worker *tuketici = arg;
    int next_consumed;
    while (!stopping()) {
        if (demo_if_due(tuketici))
            break;
        if (!get(tuketici, tuketici->input, &next_consumed))
            break;
        /* Veriyi işlerken tampon kilidi tutulmaz. */
        if (!pause_worker(tuketici->ms))
            break;
        /* Çıkış tamponu tanımlıysa bu tüketici aynı zamanda üretici oluyor. */
        if (tuketici->output >= 0) {
            if (next_consumed == INT_MAX)
                next_consumed = 0;
            else
                next_consumed++;
            if (!put(tuketici, tuketici->output, next_consumed))
                break;
        }
    }
    /* Tüketici işi bitince durumunu güncelliyoruz. */
    pthread_mutex_lock(&mutex);
    set_state(tuketici, DONE, -1);
    pthread_mutex_unlock(&mutex);
    return NULL;
}
