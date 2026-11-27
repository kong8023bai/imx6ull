#include "../include/mailbox.h"
#include "../include/linkqueue.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>

 Link_t *pmail = NULL;
Link_t *create_mailbox_system()
{  
    pmail = create_link();
    if (NULL == pmail)
    {
        printf("create_link error\n");
        return NULL;
    }

    return pmail;
}

int register_thread_mailbox(Link_t *pmail, char *name, void *(*pfun)(void *))
{
    Node_t *pinsert = malloc(sizeof(Node_t));
    if (NULL == pinsert)
    {
        printf("malloc error\n");
        return -1;
    }

    memset(pinsert, 0, sizeof(*pinsert));
    strncpy(pinsert->data.name, name, sizeof(pinsert->data.name) - 1);

    pinsert->data.pfun = pfun;
    pinsert->data.pque = create_link_queue();
    if (NULL == pinsert->data.pque)
    {
        printf("create_link_queue error\n");
        free(pinsert);
        return -1;
    }
    pthread_mutex_init(&pinsert->data.mutex, NULL);
    sem_init(&pinsert->data.sem, 0, 0);

    /* 关键：先入链，再起线程。线程一起来就能找到自己 */
    pinsert->pnext = pmail->phead;
    pmail->phead   = pinsert;
    pmail->clen++;

    if (0 != pthread_create(&pinsert->data.tid, NULL, pfun, NULL))
    {
        printf("create thread %s error\n", name);
        return -1;
    }

    return 0;
}

void destroy_mailbox(Link_t *pmail)
{
    Node_t *ptmp = pmail->phead;
    while (ptmp != NULL)
    {
        pthread_join(ptmp->data.tid, NULL);
        destroy_link_queue(ptmp->data.pque);
        pthread_mutex_destroy(&ptmp->data.mutex);
        sem_destroy(&ptmp->data.sem);
        ptmp = ptmp->pnext;
    }
    destroy_link(pmail);
}

/* 唤醒所有阻塞在 sem_wait 的线程，配合 system_run_flag=0 使用 */
void mailbox_stop(Link_t *pmail)
{
    Node_t *ptmp = pmail->phead;
    while (ptmp != NULL)
    {
        sem_post(&ptmp->data.sem);
        ptmp = ptmp->pnext;
    }
}

int send_mail_msg(char *send_name, struct msgdata mydata, char *recv_name)
{
    Node_t *ptmp = pmail->phead;
    while (ptmp != NULL)
    {
        if (0 == strcmp(ptmp->data.name, recv_name))
        {
            break;
        }
        ptmp = ptmp->pnext;
    }
    if (NULL == ptmp)
    {
        printf("Not recv name\n");
        return -1;
    }
    struct msg qdata;
    qdata.data = mydata;
    strcpy(qdata.send_name, send_name);
    strcpy(qdata.recv_name, recv_name);

    pthread_mutex_lock(&ptmp->data.mutex);
    push_link_queue(ptmp->data.pque, qdata);
    sem_post(&ptmp->data.sem);
    pthread_mutex_unlock(&ptmp->data.mutex);

    return 0;
}


int recv_mail_msg(struct msgdata *mydata, char *send_name)
{
    Node_t *ptmp = pmail->phead;
    pthread_t mytid = pthread_self();

    while (ptmp != NULL)
    {
        if (ptmp->data.tid == mytid)
        {
            break;
        }
        ptmp = ptmp->pnext;
    }
    if (NULL == ptmp)
    {
        printf("Not have this thread\n");
        return -1;
    }
    int ret = 0;
    struct msg qdata;
    sem_wait(&ptmp->data.sem);
    pthread_mutex_lock(&ptmp->data.mutex);
    ret = pop_link_queue(ptmp->data.pque, &qdata);
    if (-1 == ret)
    {
        pthread_mutex_unlock(&ptmp->data.mutex);
        return -1;
    }
    pthread_mutex_unlock(&ptmp->data.mutex);

    strcpy(send_name, qdata.send_name);
    *mydata = qdata.data;

    return 0;
}

/* 带超时的接收：最多等 ms 毫秒
 *   0   = 收到一条消息
 *  -1   = 超时或没有消息（调用方继续干别的，比如 lv_timer_handler） */
int recv_mail_msg_timeout(struct msgdata *mydata, char *send_name, int ms)
{
    Node_t *ptmp = pmail->phead;
    pthread_t mytid = pthread_self();
    struct msg qdata;
    struct timespec ts;
    int ret;

    while (ptmp != NULL && ptmp->data.tid != mytid) ptmp = ptmp->pnext;
    if (NULL == ptmp) return -1;

    /* sem_timedwait 用的是 CLOCK_REALTIME 绝对时间 */
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_nsec += (long)ms * 1000000L;
    ts.tv_sec  += ts.tv_nsec / 1000000000L;
    ts.tv_nsec %= 1000000000L;

    if (0 != sem_timedwait(&ptmp->data.sem, &ts)) return -1;   /* 超时 */

    pthread_mutex_lock(&ptmp->data.mutex);
    ret = pop_link_queue(ptmp->data.pque, &qdata);
    pthread_mutex_unlock(&ptmp->data.mutex);
    if (0 != ret) return -1;

    strcpy(send_name, qdata.send_name);
    *mydata = qdata.data;
    return 0;
}