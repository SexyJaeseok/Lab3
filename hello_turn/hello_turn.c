/* 부모 쓰레드와 자식 쓰레드가 1초마다 번갈아 "hello parent", "hello child"를 출력한다.
 * 이진 플래그 turn 하나와 뮤텍스, 조건변수로 순서를 맞춘다.
 * 사용법: ./hello_turn [반복 횟수] */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define PARENT 0
#define CHILD 1

int turn = PARENT;                 /* 이진 플래그: 지금 출력할 차례 */
int count = 5;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void say(int me, const char *msg)
{
    pthread_mutex_lock(&lock);
    while (turn != me)             /* 내 차례가 아니면 기다린다 */
        pthread_cond_wait(&cond, &lock);
    printf("%s\n", msg);
    fflush(stdout);
    sleep(1);
    turn = !me;                    /* 차례를 넘긴다 */
    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&lock);
}

void *child(void *p)
{
    int i;

    (void)p;
    for (i = 0; i < count; i++)
        say(CHILD, "hello child");
    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t tid;
    int i;

    if (argc > 1)
        count = atoi(argv[1]);
    pthread_create(&tid, NULL, child, NULL);
    for (i = 0; i < count; i++)
        say(PARENT, "hello parent");
    pthread_join(tid, NULL);
    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cond);
    return 0;
}
