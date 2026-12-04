/* 생산자-소비자 문제: 제한 버퍼(Bounded Buffer)
 * 사용법: ./bounded_buffer [생산자 수] [소비자 수] [생산자당 개수]
 * 뮤텍스 1개와 조건변수 2개(not_full, not_empty)로 동기화한다. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define BUF_SIZE 5

struct bbuf {
    int item[BUF_SIZE];
    int in, out, count;        /* 원형 큐 */
    pthread_mutex_t lock;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
};

struct bbuf buf;
int per_producer = 10;

void buf_init(struct bbuf *b)
{
    b->in = b->out = b->count = 0;
    pthread_mutex_init(&b->lock, NULL);
    pthread_cond_init(&b->not_full, NULL);
    pthread_cond_init(&b->not_empty, NULL);
}

/* 출력은 버퍼 개수가 맞게 보이도록 락을 잡은 상태에서 한다 */
void buf_put(struct bbuf *b, int v, int id)
{
    pthread_mutex_lock(&b->lock);
    while (b->count == BUF_SIZE)            /* 가득 차 있으면 기다린다 */
        pthread_cond_wait(&b->not_full, &b->lock);
    b->item[b->in] = v;
    b->in = (b->in + 1) % BUF_SIZE;
    b->count++;
    if (v >= 0)
        printf("생산자 %d: put %3d  (버퍼에 %d개)\n", id, v, b->count);
    else
        printf("main: 종료 표시 -1 put  (버퍼에 %d개)\n", b->count);
    pthread_cond_signal(&b->not_empty);
    pthread_mutex_unlock(&b->lock);
}

int buf_get(struct bbuf *b, int id)
{
    int v;

    pthread_mutex_lock(&b->lock);
    while (b->count == 0)                   /* 비어 있으면 기다린다 */
        pthread_cond_wait(&b->not_empty, &b->lock);
    v = b->item[b->out];
    b->out = (b->out + 1) % BUF_SIZE;
    b->count--;
    if (v >= 0)
        printf("                              소비자 %d: get %3d  (버퍼에 %d개)\n", id, v, b->count);
    pthread_cond_signal(&b->not_full);
    pthread_mutex_unlock(&b->lock);
    return v;
}

void *producer(void *p)
{
    int id = (int)(long)p;
    int i;

    for (i = 0; i < per_producer; i++) {
        buf_put(&buf, id * 100 + i, id);    /* 누가 만든 값인지 알 수 있게 */
        usleep(rand() % 100000);
    }
    return NULL;
}

void *consumer(void *p)
{
    int id = (int)(long)p;
    long got = 0;

    while (1) {
        if (buf_get(&buf, id) < 0)          /* 종료 표시 */
            break;
        got++;
        usleep(rand() % 300000);            /* 소비가 더 느리게 */
    }
    return (void *)got;
}

int main(int argc, char *argv[])
{
    int np = argc > 1 ? atoi(argv[1]) : 2;
    int nc = argc > 2 ? atoi(argv[2]) : 2;
    pthread_t *pt, *ct;
    long total = 0;
    void *ret;
    int i;

    if (argc > 3)
        per_producer = atoi(argv[3]);
    if (np < 1 || nc < 1 || per_producer < 1) {
        fprintf(stderr, "사용법: %s [생산자 수] [소비자 수] [생산자당 개수]\n", argv[0]);
        return 1;
    }
    srand(getpid());
    buf_init(&buf);
    pt = malloc(sizeof(pthread_t) * np);
    ct = malloc(sizeof(pthread_t) * nc);

    printf("생산자 %d, 소비자 %d, 버퍼 크기 %d, 생산자당 %d개\n", np, nc, BUF_SIZE, per_producer);
    for (i = 0; i < np; i++)
        pthread_create(&pt[i], NULL, producer, (void *)(long)(i + 1));
    for (i = 0; i < nc; i++)
        pthread_create(&ct[i], NULL, consumer, (void *)(long)(i + 1));

    for (i = 0; i < np; i++)
        pthread_join(pt[i], NULL);
    /* 생산이 모두 끝나면 소비자 수만큼 종료 표시(-1)를 넣는다 */
    for (i = 0; i < nc; i++)
        buf_put(&buf, -1, 0);
    for (i = 0; i < nc; i++) {
        pthread_join(ct[i], &ret);
        printf("소비자 %d: %ld개 꺼냄\n", i + 1, (long)ret);
        total += (long)ret;
    }
    printf("생산 %d개, 소비 %ld개\n", np * per_producer, total);

    free(pt);
    free(ct);
    return 0;
}
