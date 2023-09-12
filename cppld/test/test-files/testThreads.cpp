/*#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct _thread_data_t {
    int id;
} _thread_data_t;

void* threadFunc(void* param) {
    _thread_data_t* data = (_thread_data_t*) param;
    printf("hi :3\n");
    char* ptr = (char*) malloc(50000);

    for (int i{0}; i < 50000; ++i) {
        *(ptr + i) = 42;
    }
    free(ptr);
    pthread_exit(NULL);
}

int main() {
    pthread_t fred[5];
    _thread_data_t thrata[5];
    for (int i{0}; i < 5; ++i) {
        pthread_create(&fred[i], NULL, threadFunc, &thrata[i]);
    }
    for (int i{0}; i < 5; ++i) {
        pthread_join(fred[i], NULL);
    }
    return 0;
}*/

__thread int i;
extern __thread struct state s;
static __thread char* p;
int main() {
    return 0;
}