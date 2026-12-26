#include "project.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* Satırdaki yorumları ve boşlukları temizliyoruz ki ayarı okumak daha kolay olsun. */
static void clean_line(char *line)
{
    char *comment = strstr(line, "//");
    if (comment) *comment = '\0';
    comment = strchr(line, '#');
    if (comment) *comment = '\0';
    int j = 0;
    for (int i = 0; line[i]; i++) {
        if (!isspace((unsigned char)line[i]))
            line[j++] = line[i];
    }
    line[j] = '\0';
}

/* Threadin ismini dizide arıyoruz. Bulamazsak -1 dönüyoruz. */
static int find_worker(char *id)
{
    for (int i = 0; i < worker_count; i++) {
        if (strcmp(workers[i].id, id) == 0)
            return i;
    }
    return -1;
}

/* A, B gibi tampon isimlerini dizideki sıra numarasına çeviriyoruz. */
static int buffer_id(char *name)
{
    if (name[0] >= 'A' && name[0] <= 'Z' && name[1] == '\0')
        return name[0] - 'A';
    return -1;
}

/* Thread ismi P1 veya C2 gibi doğru biçimde yazılmış mı kontrol ediyoruz. */
static int valid_id(char *id, char type)
{
    if (id[0] != type || !id[1] || strlen(id) >= ID_LEN)
        return 0;
    for (int i = 1; id[i]; i++) {
        if (!isdigit((unsigned char)id[i])) return 0;
    }
    return 1;
}

/* Dosyadan okunan yazıyı sayıya çevirip verilen sınırlar içinde mi bakıyoruz. */
static int number(char *text, int max)
{
    char *end;
    long n = strtol(text, &end, 10);
    if (*end || n < 1 || n > max) return -1;
    return (int)n;
}

/* P1>A, A>C1 veya A>C1>B satırını parçalayarak threadin hangi tamponlarla çalışacağını buluyoruz. */
static int read_link(char *line)
{
    char *middle = strchr(line, '>');
    *middle = '\0';
    middle++;
    char *last = strchr(middle, '>');
    if (last) {
        *last = '\0';
        last++;
    }

    char *id;
    int input = -1, output = -1;
    if (valid_id(line, 'P') && !last) {
        id = line;
        output = buffer_id(middle);
        if (output < 0) return 0;
    } else if (valid_id(middle, 'C')) {
        id = middle;
        input = buffer_id(line);
        if (input < 0) return 0;
        if (last) {
            output = buffer_id(last);
            if (output < 0) return 0;
        }
    } else {
        return 0;
    }
    if (worker_count == MAX_W || find_worker(id) >= 0) return 0;
    Worker *w = &workers[worker_count];
    strcpy(w->id, id);
    w->input = input;
    w->output = output;
    w->index = worker_count;
    w->target = -1;
    worker_count++;
    return 1;
}

/* Ayar dosyasını iki kere okuyoruz. İlkinde tampon ve threadleri, ikincisinde çalışma aralıklarını belirliyoruz. */
int load_config(const char *path)
{
    FILE *file = fopen(path, "r");
    if (!file) {
        perror(path);
        return -1;
    }
    char line[256];
    int line_no = 0, ok = 1;

    /* İlk okumada tamponları ve thread bağlantılarını oluştur. */
    while (fgets(line, sizeof(line), file)) {
        line_no++;
        if (strlen(line) == sizeof(line) - 1) { ok = 0; break; }
        clean_line(line);
        if (!line[0]) continue;
        int len = strlen(line);
        if (line[1] == '[' && line[len-1] == ']' && line[0] >= 'A' && line[0] <= 'Z') {
            int b = line[0] - 'A';
            line[len-1] = '\0';
            int cap = number(line + 2, MAX_CAP);
            if (cap < 0 || buffers[b].capacity) { ok = 0; break; }
            buffers[b].capacity = cap;
        } else if (strncmp(line, "t:", 2) == 0) {
            if (duration) { ok = 0; break; }
            duration = number(line + 2, 86400);
            if (duration < 0) { ok = 0; break; }
        } else if (strchr(line, '>')) {
            if (!read_link(line)) { ok = 0; break; }
        } else if (!strchr(line, ':')) {
            ok = 0;
            break;
        }
    }
    if (ferror(file)) ok = 0;

    /* İkinci okumada süreleri ata. Dosya sırası önemli değildir. */
    if (ok) {
        rewind(file);
        line_no = 0;
        while (fgets(line, sizeof(line), file)) {
            line_no++;
            clean_line(line);
            if (strncmp(line, "t:", 2) == 0) continue;
            if (strncmp(line, "deadlock:", 9) == 0) {
                char *comma = strchr(line + 9, ',');
                if (demo || !comma) { ok = 0; break; }
                *comma = '\0';
                demo_ids[0] = find_worker(line + 9);
                demo_ids[1] = find_worker(comma + 1);
                demo = 1;
            } else if (strchr(line, ':')) {
                char *colon = strchr(line, ':');
                *colon = '\0';
                int i = find_worker(line);
                int ms = number(colon + 1, 60000);
                if (i < 0 || ms < 0 || workers[i].ms) { ok = 0; break; }
                workers[i].ms = ms;
            }
        }
        if (ferror(file)) ok = 0;
    }
    fclose(file);
    if (!ok) {
        fprintf(stderr, "Yapılandırma hatası: satır %d\n", line_no);
        return -1;
    }

    int p = 0, c = 0;
    for (int i = 0; i < worker_count; i++) {
        Worker *w = &workers[i];
        if (!w->ms || (w->input >= 0 && !buffers[w->input].capacity) ||
            (w->output >= 0 && !buffers[w->output].capacity)) {
            fprintf(stderr, "%s: zamanlama veya tampon eksik.\n", w->id);
            return -1;
        }
        if (w->input < 0) p++;
        else c++;
    }
    if (worker_count < 3 || duration < 1 || !p || !c) {
        fprintf(stderr, "Süre ve en az 3 işçi (üretici ve tüketici) gerekli.\n");
        return -1;
    }
    if (demo) {
        int a = demo_ids[0], b = demo_ids[1];
        if (a < 0 || b < 0 || workers[a].input != 0 || workers[b].input != 1 || duration < 3) {
            fprintf(stderr, "Deadlock için A ve B girdili iki tüketici, t>=3 gerekli.\n");
            return -1;
        }
    }
    return 0;
}
