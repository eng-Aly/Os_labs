#ifndef CALTRAIN_HEADER
#define CALTRAIN_HEADER

#include <pthread.h>
#include <stdbool.h>

struct station {
    pthread_mutex_t lock;
    pthread_cond_t train_arrived;
    pthread_cond_t train_ready;

    int waiting_passengers;
    int available_seats;
    int boarding_passengers;
};

void station_init(struct station *station);

void station_load_train(struct station *station, int count);

void station_wait_for_train(struct station *station);

void station_on_board(struct station *station);

#endif