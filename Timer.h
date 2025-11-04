#ifndef TIMER_H
#define TIMER_H

#include <xc.h>
#include <stdio.h>
#include "UART2.h"

void increment_seconds();   //Function to increment seconds by 1 or by 5 (after seconds has been incrementin by 1 for at least 10 increments))
void increment_minutes();   //Function to increment minutes by 1
void decrement_seconds();   //Function to decrement seconds by 1
void decrement_minutes();   //Function to decrement minutes by 1
void reset();       //Function to reset timer to 00:00
void clear();       //Function to reset timer to 00:00 and prints CLR statement to terminal
void countdown();   //Function to countdown timer (has no roll back functionality for minutes) and sets alarm_flag when timer reaches 00:00

void print_update();        //Prints current time with SET statement
void print_countdown();     //Prints time as it is counting down with CNT statement
void print_clear();         //Prints 00:00 time with CLR statement
void print_paused();        //Prints current time with PAUSED statement
void print_alarm();         //Prints 00:00 time with FIN...ALARM statement

#endif