#include <pthread.h>
#include "caltrain.h"

void station_init(struct station *station)
{
    pthread_mutex_init(&station->lock, NULL);
    pthread_cond_init(&station->train_arrived, NULL);
    pthread_cond_init(&station->train_ready, NULL);

    station->waiting_passengers = 0;
    station->available_seats = 0;
    station->boarding_passengers = 0;
}

void station_load_train(struct station *station, int count)
{
    pthread_mutex_lock(&station->lock);

    station->available_seats = count;


    if (count > 0)
        pthread_cond_broadcast(&station->train_arrived);

    
    while ((station->available_seats > 0 && station->waiting_passengers > 0) ||
           station->boarding_passengers > 0)
    {
        pthread_cond_wait(&station->train_ready, &station->lock);
    }

    station->available_seats = 0;

    pthread_mutex_unlock(&station->lock);
}

void station_wait_for_train(struct station *station)
{
    pthread_mutex_lock(&station->lock);

    station->waiting_passengers++;


    while (station->available_seats == 0)
    {
        pthread_cond_wait(&station->train_arrived, &station->lock);
    }

    // Take a seat
    station->available_seats--;
    station->waiting_passengers--;
    station->boarding_passengers++;

    pthread_mutex_unlock(&station->lock);
}

void station_on_board(struct station *station)
{
    pthread_mutex_lock(&station->lock);

    station->boarding_passengers--;


    if (station->boarding_passengers == 0 &&
        (station->available_seats == 0 || station->waiting_passengers == 0))
    {
        pthread_cond_signal(&station->train_ready);
    }

    pthread_mutex_unlock(&station->lock);
}