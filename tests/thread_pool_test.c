#include "../Networking/Systems/ThreadPool.h"

#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>

static void *count_execution(void *arg) {
    atomic_int *count = arg;
    atomic_fetch_add(count, 1);
    return NULL;
}

int main(void) {
    atomic_int caller_owned_arg = 0;
    ThreadJob *unsubmitted = threadJobConstructor(count_execution, &caller_owned_arg);
    assert(unsubmitted != NULL);
    assert(unsubmitted->job == count_execution);
    assert(unsubmitted->arg == &caller_owned_arg);
    threadJobDestructor(unsubmitted);
    assert(atomic_load(&caller_owned_arg) == 0);
    threadJobDestructor(NULL);

    // Empty pools must wake all workers and finish shutdown.
    threadPoolDestructor(threadPoolConstructor(4));
    threadPoolDestructor(NULL);

    // Immediate shutdown must execute every queued job exactly once.
    for (int round = 0; round < 10; round++) {
        atomic_int counts[128];
        ThreadPool *pool = threadPoolConstructor(4);
        assert(pool != NULL);
        for (int i = 0; i < 128; i++) {
            atomic_init(&counts[i], 0);
            ThreadJob *job = threadJobConstructor(count_execution, &counts[i]);
            assert(job != NULL);
            pool->addWork(pool, job);
        }
        ThreadJob *no_callback = threadJobConstructor(NULL, NULL);
        assert(no_callback != NULL);
        pool->addWork(pool, no_callback);
        threadPoolDestructor(pool);
        for (int i = 0; i < 128; i++) {
            assert(atomic_load(&counts[i]) == 1);
        }
    }

    puts("Thread job ownership and pool shutdown checks passed.");
    return 0;
}
