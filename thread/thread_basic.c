/* 쓰레드 기본 함수 연습: pthread_create, pthread_join, pthread_self, pthread_mutex */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NTHREAD 4
#define LOOP 100000

long counter_nolock = 0;   /* 뮤텍스 없이 증가시키는 변수 */
long counter_lock = 0;     /* 뮤텍스로 보호하는 변수 */
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

struct arg {
    int id;
    long sum;              /* 쓰레드가 계산한 결과를 돌려받는 곳 */
};

void *worker(void *p)
{
    struct arg *a = p;
    int i;

    printf("[thread %d] 시작 (tid=%lu)\n", a->id, (unsigned long)pthread_self());
    for (i = 0; i < LOOP; i++) {
        counter_nolock++;

        pthread_mutex_lock(&lock);
        counter_lock++;
        pthread_mutex_unlock(&lock);
    }
    a->sum = (long)(a->id + 1) * 100;
    printf("[thread %d] 종료\n", a->id);
    return a;
}

int main(void)
{
    pthread_t tid[NTHREAD];
    struct arg args[NTHREAD];
    void *ret;
    int i;

    for (i = 0; i < NTHREAD; i++) {
        args[i].id = i;
        args[i].sum = 0;
        if (pthread_create(&tid[i], NULL, worker, &args[i]) != 0) {
            perror("pthread_create");
            exit(1);
        }
    }

    for (i = 0; i < NTHREAD; i++) {
        pthread_join(tid[i], &ret);
        printf("[main] thread %d join, 돌려받은 값 = %ld\n",
               ((struct arg *)ret)->id, ((struct arg *)ret)->sum);
    }

    printf("기대값          : %d\n", NTHREAD * LOOP);
    printf("뮤텍스 없이 증가: %ld\n", counter_nolock);
    printf("뮤텍스로 증가   : %ld\n", counter_lock);
    pthread_mutex_destroy(&lock);
    return 0;
}
