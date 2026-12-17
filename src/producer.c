#include "project.h"
#include <limits.h>

/* Lab 07 deki uretici sınıfının run metodu gibi çalışır. Süre bitene kadar sayı üretip put ile tampona koyar. */
void *uretici_run(void *arg)
{
    Worker *uretici = arg;
    while (pause_worker(uretici->ms)) {
        /* Üreticiler aynı sayaçtan sırayla tamsayı üretir. */
        pthread_mutex_lock(&mutex);
        int next_produced = (int)(++next_value % INT_MAX);
        pthread_mutex_unlock(&mutex);
        if (!put(uretici, uretici->output, next_produced))
            break;
    }
    /* Thread artık üretim yapmayacak, durumunu bitmiş olarak değiştiriyoruz. */
    pthread_mutex_lock(&mutex);
    set_state(uretici, DONE, -1);
    pthread_mutex_unlock(&mutex);
    return NULL;
}
