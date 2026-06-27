#include "threading.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

// Optional: DEBUG_LOG enabled as requested
//#define DEBUG_LOG(msg,...)
#define DEBUG_LOG(msg,...) printf("threading: " msg "\n" , ##__VA_ARGS__)
#define ERROR_LOG(msg,...) printf("threading ERROR: " msg "\n" , ##__VA_ARGS__)

void* threadfunc(void* thread_param)
{
    // Obtain thread arguments from the parameter
    struct thread_data* thread_func_args = (struct thread_data *) thread_param;

    DEBUG_LOG("Thread started. Waiting %d ms to obtain mutex...", thread_func_args->wait_to_obtain_ms);

    // Wait before obtaining the mutex (usleep takes microseconds, so multiply ms by 1000)
    usleep(thread_func_args->wait_to_obtain_ms * 1000);

    // Obtain mutex
    if (pthread_mutex_lock(thread_func_args->mutex) != 0) {
        ERROR_LOG("Failed to lock mutex.");
        thread_func_args->thread_complete_success = false;
        return thread_param;
    }

    DEBUG_LOG("Mutex obtained. Holding for %d ms...", thread_func_args->wait_to_release_ms);

    // Wait before releasing the mutex
    usleep(thread_func_args->wait_to_release_ms * 1000);

    // Release mutex
    if (pthread_mutex_unlock(thread_func_args->mutex) != 0) {
        ERROR_LOG("Failed to unlock mutex.");
        thread_func_args->thread_complete_success = false;
        return thread_param;
    }

    DEBUG_LOG("Mutex released. Thread execution complete.");
    
    // Mark as successful
    thread_func_args->thread_complete_success = true;

    return thread_param;
}

bool start_thread_obtaining_mutex(pthread_t *thread, pthread_mutex_t *mutex, int wait_to_obtain_ms, int wait_to_release_ms)
{
    // Allocate memory for thread_data
    struct thread_data* data = (struct thread_data*) malloc(sizeof(struct thread_data));
    if (data == NULL) {
        ERROR_LOG("Memory allocation failed for thread_data.");
        return false;
    }

    // Setup mutex and wait arguments
    data->mutex = mutex;
    data->wait_to_obtain_ms = wait_to_obtain_ms;
    data->wait_to_release_ms = wait_to_release_ms;
    data->thread_complete_success = false; // Initialize to false prior to thread execution

    DEBUG_LOG("Attempting to create thread...");

    // Pass thread_data to the created thread using threadfunc() as the entry point
    int rc = pthread_create(thread, NULL, threadfunc, data);
    if (rc != 0) {
        ERROR_LOG("Failed to create thread. Error code: %d", rc);
        free(data); // Free the allocated memory to prevent a leak if creation fails
        return false;
    }

    DEBUG_LOG("Thread created successfully.");
    return true;
}