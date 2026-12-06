/*
 * (C) 2026, Cornell University
 * All rights reserved.
 *
 * Description: cooperative threads and synchronization
 */

#include <sys/queue.h>
#include "print.c"
#include "thread.h"

/* Student's code goes here (Cooperative Threads). */
/* Define the TCB and helper functions (if needed) for cooperative threads. */
struct thread TCB[MAX_THREADS]; // Thread Control Block
int current_idx;

void free_terminated() {
    for (int j = 1; j < MAX_THREADS; j++) {          // start at 1: never touch main
        if (TCB[j].status == THREAD_TERMINATED && j != current_idx) {
            free(TCB[j].stack);
            TCB[j].stack = NULL;
            TCB[j].status = THREAD_UNUSED;            // slot can be reused
        }
    }
}
/* Student's code ends here. */

void thread_init() {
    /* Student's code goes here (Cooperative Threads). */
    TCB[0].id = 0;
    TCB[0].status = THREAD_RUNNING;
    current_idx = 0;
    /* Student's code ends here. */
}

void ctx_entry() {
    /* Student's code goes here (Cooperative Threads). */
    TCB[current_idx].entry(TCB[current_idx].arg);
    thread_exit();
    /* Student's code ends here. */
}

void thread_create(void (*entry)(void *arg), void *arg) {
    /* Student's code goes here (Cooperative Threads). */
    // 1. find free slot
    int i;
    for (i = 1; i < MAX_THREADS; i++) {
        if (TCB[i].status == THREAD_UNUSED) break;
    }
    if (i == MAX_THREADS) {                  // <- new: no free slot found
        printf("no free thread slot\n\r");
        _end();
    }
    // 2. fill it in
    TCB[i].id = i;
    TCB[i].entry = entry;               // store the function pointer
    TCB[i].arg   = arg;
    TCB[i].stack = malloc(STACK_SIZE);
    TCB[i].status = THREAD_READY;
    // 3. switch to a new thread
    int old = current_idx;
    TCB[old].status = THREAD_READY;
    TCB[i].status   = THREAD_RUNNING;   // new thread takes the CPU
    current_idx = i;
    ctx_start(&TCB[old].sp, (char*)TCB[i].stack + STACK_SIZE);
    // Step 4: we get here when some thread switches back to us
    free_terminated();
    /* Student's code ends here. */
}

void thread_yield() {
    /* Student's code goes here (Cooperative Threads). */
    // 1. find the next READY thread, round-robin
    int next = -1;
    for (int k = 1; k < MAX_THREADS; k++) {
        int j = (current_idx + k) % MAX_THREADS;
        if (TCB[j].status == THREAD_READY) {next = j; break; }
    }
    // 2. nobody else can run 
    if (next == -1) {
        if (TCB[current_idx].status == THREAD_TERMINATED) _end();
        if (TCB[current_idx].status == THREAD_WAITING) {
            printf("deadlock: everyone is waiting\n\r");
            _end();
        }
        return;
    }
    // 3. switch
    int old = current_idx;
    if (TCB[old].status == THREAD_RUNNING) TCB[old].status = THREAD_READY;
    TCB[next].status = THREAD_RUNNING;
    current_idx = next;
    ctx_switch(&TCB[old].sp, TCB[current_idx].sp);

    free_terminated();

    /* Student's code ends here. */
}

void thread_exit() {
    /* Student's code goes here (Cooperative Threads). */
    TCB[current_idx].status = THREAD_TERMINATED;
    thread_yield();
    /* Student's code ends here. */
}

/* Student's code goes here (Cooperative Threads). */
/* Define helper functions (if needed) for conditional variables. */

/* Student's code ends here. */

void cv_init(struct cv *condition) {
    /* Student's code goes here (Cooperative Threads). */
    condition -> head = 0;
    condition -> tail = 0;
    condition -> count = 0;
    /* Student's code ends here. */
}

void cv_wait(struct cv *condition) {
    /* Student's code goes here (Cooperative Threads). */
    condition->waiting[condition->tail] = current_idx;
    condition->tail = (condition->tail + 1) % MAX_THREADS;
    condition->count += 1;

    TCB[current_idx].status = THREAD_WAITING;
    thread_yield();
    /* Student's code ends here. */
}

void cv_signal(struct cv *condition) {
    /* Student's code goes here (Cooperative Threads). */
    if (condition->count == 0) return;

    int idx = condition -> waiting[condition->head];
    condition->head = (condition->head+1) % MAX_THREADS;
    condition->count -= 1;

    TCB[idx].status = THREAD_READY;
    /* Student's code ends here. */
}

#define BUF_SIZE 3
void* buffer[BUF_SIZE];
int count = 0;
int head = 0, tail = 0;
struct cv nonempty, nonfull;

void produce(void* arg) {
    while (1) {
        while (count == BUF_SIZE) cv_wait(&nonfull);
        /* At this point, the buffer is not full. */

        /* Student's code goes here (Cooperative Threads). */
        /* Print out the producer ID using the arg parameter. */
        printf("producer %d\n\r", *(int*)arg);
        /* Student's code ends here. */
        buffer[tail] = arg;
        tail = (tail + 1) % BUF_SIZE;
        count += 1;
        cv_signal(&nonempty);
    }
}

void consume(void *arg) {
    while (1) {
        while (count == 0) cv_wait(&nonempty);
        /* At this point, the buffer is not empty. */

        /* Student's code goes here (Cooperative Threads). */
        /* Print out the consumer ID using the arg parameter. */
        printf("consumer %d\n\r", *(int*)arg);
        /* Student's code ends here. */
        void* result = buffer[head];
        head = (head + 1) % BUF_SIZE;
        count -= 1;
        cv_signal(&nonfull);
    }
}

int main() {
    thread_init();
    cv_init(&nonfull);
    cv_init(&nonempty);

    int ID[500];
    for (int i = 0; i < 500; i++) ID[i] = i;

    for (int i = 0; i < 500; i++)
        thread_create(consume, ID + i);

    for (int i = 0; i < 500; i++)
        thread_create(produce, ID + i);

    printf("main thread exits\n\r");
    thread_exit();

    /* The control flow should NEVER get here. If the main thread is the last to
     * call thread_exit(), thread_exit() should terminate the program by calling
     * the _end() in thread.s.
     * If the main thread is not the last, thread_exit() will switch the context
     * to another thread. Later, when all threads have called thread_exit(), the
     * last exited thread should then call _end() when running thread_exit(). */
}

// void hello(void* arg) {
//     printf("thread %d in slot %d\n\r", *(int*)arg, current_idx);
// }

// int main() {
//     thread_init();
//     int ids[100];
//     for (int i = 0; i < 100; i++) {
//         ids[i] = i;
//         thread_create(hello, &ids[i]);
//     }
//     printf("all 100 done\n\r");
//     thread_exit();
// }