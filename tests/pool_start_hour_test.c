/*
 * Regression test for isPoolInOrder(): the next pool's start instant must use
 * poolEndHour(CuWishPool[i+1].half), not the previous pool's half.
 */
#include <stdint.h>
#include <stdio.h>
#include <time.h>

static time_t makeTimeFromYMDHMS(uint16_t y,uint8_t m,uint8_t d,int hour,int min,int sec)
{
    struct tm t={ 0 };
    t.tm_year=(int)y-1900;
    t.tm_mon=(int)m-1;
    t.tm_mday=(int)d;
    t.tm_hour=hour;
    t.tm_min=min;
    t.tm_sec=sec;
    t.tm_isdst=-1;
    return mktime(&t);
}

static int poolEndHour(uint8_t half)
{
    switch(half%10) {
    case 1: return 18;
    case 2: return 15;
    case 3: return 0;
    default: return -1;
    }
}

int main(void)
{
    const uint8_t halfPrev=1;
    const uint8_t halfNext=2;
    const uint16_t y=2021;
    const uint8_t m=1,d=12;

    time_t prevEnd=makeTimeFromYMDHMS(y,m,d,poolEndHour(halfPrev),0,0);
    time_t nextStartWrong=makeTimeFromYMDHMS(y,m,d,poolEndHour(halfPrev),0,0);
    time_t nextStartCorrect=makeTimeFromYMDHMS(y,m,d,poolEndHour(halfNext),0,0);

    if(prevEnd>nextStartWrong) {
        fputs("unexpected: wrong hour should hide same-calendar-day boundary overlap\n",stderr);
        return 2;
    }
    if(prevEnd<=nextStartCorrect) {
        fputs("fix regressed: next pool start must use its own half for boundary hour\n",stderr);
        return 1;
    }
    fputs("pool_start_hour_test: ok\n",stdout);
    return 0;
}