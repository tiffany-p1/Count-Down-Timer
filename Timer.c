/*
 * File:   Timer.c
 * Author: Aidan Javer, Jason Nguyen, Tiffany Pham
 *
 * Created on October 22, 2025, 11:32 PM
 */

#include "xc.h"
#include "Timer.h"

uint16_t max = 0;   //Flag for if timer is set at the maximum value of 59:59
volatile uint16_t timer_zero = 1;   //Flag for if timer is set at minimum value of 00:00
char time_str[10] = "00m : 00s";    //String used to display time
char set_str[19];   //String buffer used in the SET state ("SET ##m : ##s")
char cnt_str[19];   //String buffer used in the ON state ("CNT ##m : ##s")
char clr_str[19];   //String buffer used when the timer is cleared in either ON or PAUSE state (CLR 00m : 00s))
char paused_str[21];    //String buffer used when in the PAUSE state (PAUSED ##m : ##s)
char alarm_str[26];     //String buffer used when in the ALARM state (FIN 00m : 00s - ALARM)
volatile uint16_t alarm_flag = 0;       //Flag for when timer has reached 00:00 when counting down
volatile uint16_t inc_by_five = 0;      //Flag to initiate incrementing by 5
volatile uint16_t sec_inc_count = 0;    //Counter to keep track of how long seconds has been incrementing by 1 for

//Function to increment seconds by 1 or 5
void increment_seconds() {
    if (max) {      //If timer is at 59:59, rollover to 00:00
        time_str[7] = '0';
        time_str[6] = '0';
        time_str[1] = '0';
        time_str[0] = '0';
        max = 0;    //Clear max timer value flag
        timer_zero = 1;     //Set timer 00:00 flag
        if (!inc_by_five)   //If not incrementing by five, increase the increment_by_one counter
            sec_inc_count++;
        
        return;     //Return since time has been incremented already
    }
    
    timer_zero = 0;     //If timer is 00:00, function would have returned so if code has reached this point, timer must not be 00:00
    //If user has held PB1 down for 10+ increments of 1, increment seconds by 5 instead of 1
    //Ensure that seconds value ends in 0 or 5 before incrementing by 5 even if PB1 has been held down for 10+ increments of 1
    if (inc_by_five && (time_str[7] == '0' || time_str[7] == '5')) {
        if (time_str[0] == '5' && time_str[1] == '9') {     //If minutes is 59
            if (time_str[6] == '5' && time_str[7] == '5') {     //If seconds if 55 (59:55)
                time_str[7] = '9';  //Increment seconds to 59 instead of rolling over to 00 immediately
                max = 1;    //Set max timer value flag
                return;     //Return since timer has been incremented already
            }
        }
        if (time_str[7] == '5') {   //If seconds value ends in 5
            time_str[7] = '0';      //Increment by 5 so increment to 0
            if (time_str[6] == '5') {   //If tens-value of seconds is 5 (seconds=55)
                time_str[6] = '0';      //Rollover to 0 (seconds becomes 00)
                increment_minutes();    //Increment the minutes since seconds went from 55 to 00
            }
            else {  //If tens-value of seconds is not 5
                time_str[6]++;  //Increment tens-value of seconds (ex: 35 becomes 40)
            }
        }
        else {  //If seconds value ends in 0
            time_str[7] = '5';      //Increment by 5 so increment to 5 (no need to worry about incrementing tens-value)
        }
    }
    
    //If PB1 has been held for less than 10 increments of 1 or seconds value does not end in 0 or 5, increment by 1
    else {      
        if (time_str[7] == '9') {       //If seconds ends in 9
            time_str[7] = '0';          //Incrementing by 1 so rollover to 0
            
            if (time_str[6] == '5') {   //If tens-value of seconds is 5
                time_str[6] = '0';      //Rollover to 00 (59 becomes 00)
                increment_minutes();    //Increment minutes since seconds has rolled over
            }
            else {  //If tens-value of seconds is not 5
                time_str[6]++;      //Increment tens-value by 1 (ex: 29 becomes 30)
            }
        }
        else {      //If seconds does not end in 9
            time_str[7]++;  //Increment seconds by 1 (no need to worry about incrementing tens-value)
        }
               
        sec_inc_count++;    //Increase increment_by_one counter
        if (sec_inc_count >= 10)    //If PB1 has been held down for 10+ increments of 1, start incrementing by 5
            inc_by_five = 1;
    }
    return;
}

//Function to increment minutes by 1
void increment_minutes() {
    if (time_str[1] == '9') {   //If minutes value ends in 9
        time_str[1] = '0';      //Rollover to 0
        if (time_str[0] == '5') {   //If tens-value of minutes is 5
            time_str[0] = '0';      //Rollover to 0 (59 becomes 00))
            if (time_str[6] == '0' && time_str[7] == '0')
                timer_zero = 1;     //Set timer 00:00 flag if seconds = 00
            
            return;     //Return since minutes has been incremented
        }
        time_str[0]++;  //If tens-value of minutes is not 5, simply increment by 1
    }
    else {      //If minutes value does not end in 9
        time_str[1]++;      //Increment minutes by 1
        if (time_str[0] == '5' && time_str[1] == '9' && time_str[6] == '5' && time_str[7] == '9')
            max = 1;    //If minutes is incremented to 59 and seconds value is 59, set max timer value flag
        else {          //If timer is not 59:59
            if (max)    //If max timer flag is set
                max = 0;    //Clear max timer flag
        }
    }
    if (timer_zero)     //If timer 00:00 flag is set
        timer_zero = 0; //Clear timer 00:00 flag since if timer was set to 00:00 in this increment, function would have returned earlier
}

//Function to decrement seconds by 1
void decrement_seconds() {
    if (timer_zero) {       //If timer is at 00:00, roll back to 59:59
        time_str[7] = '9';
        time_str[6] = '5';
        time_str[1] = '9';
        time_str[0] = '5';
        timer_zero = 0;     //Clear timer 00:00 flag since timer is no longer 00:00
        max = 1;            //Set max timer flag since timer is now 59:59
        return;     //Return since seconds has been decremented already
    }
    
    if (max)        //If timer is 59:59
        max = 0;    //Clear max timer flag since to reach this point in the code, timer cannot be at 59:59
    if (time_str[7] == '0') {   //If seconds value ends in 0
        time_str[7] = '9';      //Roll back to 9
        if (time_str[6] == '0') {   //If tens-value of seconds is 0
            time_str[6] = '5';      //Roll back to 5 (00 becomes 59)
                decrement_minutes();    //Decrement minutes by 1 since seconds has rolled back
        }
        else {  //If tens-value of seconds is not 0
            time_str[6]--;      //Simply decrement tens-value of seconds by 1 (ex: 20 becomes 19)
        }
    }
    else {  //If seconds value does not end in 0
        time_str[7]--;  //Simply decrement seconds by 1
    }
    
    if (time_str[0] == '0' && time_str[1] == '0' && time_str[6] == '0' && time_str[7] == '0')
        timer_zero = 1;     //If timer has been set to 00:00, set flag
    
}

//Function to decrement minutes by 1
void decrement_minutes() {
    if (time_str[1] == '0') {       //If minutes value ends in 0
        time_str[1] = '9';          //Roll back to 9
        if(time_str[0] == '0') {    //If tens-value of minutes ends in 0
            time_str[0] = '5';      //Roll back to 5 (00 becomes 59)
            timer_zero = 0;         //Clear timer 00:00 flag since timer can no longer be 00:00
            return;     //Return since minutes has already been decremented
        }
        else {      //If tens-value of minutes does not end in 0
            time_str[0]--;      //Simply decrement tens-value by 1 (ex: 20 becomes 19)
        }
    }
    else {      //If minutes value does not end in 0
        time_str[1]--;      //Simply decrement minutes value by 1 (do not need to worry about rolling back)
    }
    
}

//Function to reset the timer to 00:00
void reset() {
    time_str[7] = '0';
    time_str[6] = '0';
    time_str[1] = '0';
    time_str[0] = '0';
    timer_zero = 1;     //Set 00:00 flag
}

//Function to reset the timer to 00:00 and also prints CLR statement afterwards
void clear() {
    reset();
    print_clear();  //Print CLR statement
}

//Function to countdown the timer, removes possibility of rolling back for the minutes
void countdown() {
    if (timer_zero) {       //If timer has reached 00:00
        alarm_flag = 1;     //Set alarm flag
        return;
    }
    
    //Logic here is similar to decrement_seconds() function above
    if (time_str[7] == '0') {
        time_str[7] = '9';
        if (time_str[6] == '0') {
            time_str[6] = '5';
            if (time_str[0] != '0' || time_str[1] != '0') {     //Only decrement minutes if they are not 00
                decrement_minutes();                            //Decrementing minutes should not rollover to 59 as it would when in SET state
            }
        }
        else {
            time_str[6]--;
        }
    }
    else {
        time_str[7]--;
    }
    if (time_str[0] == '0' && time_str[1] == '0' && time_str[6] == '0' && time_str[7] == '0') {
        timer_zero = 1;
    }
    
    print_countdown();  //Print CNT statement after every change
}

//Function to print the updated time - Used in the SET states
void print_update() {
    strcpy(set_str, "\033[2K\rSET ");   //Copies beginning SET string to set_str buffer
    strcat(set_str, time_str);      //Concatenates the current time to the set_str buffer
    Disp2String(set_str);       //Prints set_str buffer to terminal
}

//Function to print the time as it is counting down - Used in the ON state
void print_countdown() {
    strcpy(cnt_str, "\033[2K\rCNT ");   //Copies the beginning CNT string to the cnt_str buffer
    strcat(cnt_str, time_str);      //Concatenates the current time to the cnt_str buffer
    Disp2String(cnt_str);       //Prints cnt_str buffer to terminal
}

//Function to print the CLR statement with time 00:00 - Used when clearing the time in either ON or PAUSE states
void print_clear() {
    strcpy(clr_str, "\033[2K\rCLR ");   //Copies the beginning CLR string to the clr_str buffer
    strcat(clr_str, time_str);      //Concatenates the current time to the clr_str buffer
    Disp2String(clr_str);       //Prints the clr_str buffer to terminal
}

//Function to print the PAUSED statement with current time - Used in PAUSE state
void print_paused() {
    strcpy(paused_str, "\033[2K\rPAUSED ");     //Copies the beginning PAUSED string to the paused_str buffer
    strcat(paused_str, time_str);       //Concatenates the current time to the paused_state buffer
    Disp2String(paused_str);        //Prints the paused_str buffer to terminal
}

//Function to print the FIN...ALARM statement with time 00:00 - Used in ALARM state
void print_alarm() {
    strcpy(alarm_str, "\033[2K\rFIN ");     //Copies the beginning FIN string to the alarm_str buffer
    strcat(alarm_str, time_str);        //Concatenates the current time (00:00) to the alarm_str buffer
    strcat(alarm_str, " - ALARM");      //Concatenates the ending - ALARM string to the alarm_str buffer
    Disp2String(alarm_str);         //Prints the alarm_str buffer to terminal
}

