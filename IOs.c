/*
 * File:   IOs.c
 * Author: Aidan Javer, Jason Nguyen, Tiffany Pham
 *
 * Created on October 20, 2025, 4:21 PM
 */

#include "IOs.h"
#include "UART2.h"

void IOinit(void)
{
    AD1PCFG = 0xFFFF; /* keep this line as it sets I/O pins that can also be analog to be digital */
    
    TRISBbits.TRISB9 = 0;   //Setting LED1 on RB9 as output
    LED1 = 0;               //Initial state of LED1 is off
    
    TRISAbits.TRISA6 = 0;   //Setting LED2 on RA6 as output
    LED2 = 0;               //Initial state of LED2 is off
    
    TRISBbits.TRISB7 = 1;   //PB1 as input
    CNPU2bits.CN23PUE = 1;  //Setting pull-up resistor for PB1
    CNEN2bits.CN23IE = 1;   //Enabling interrupt for PB1
    
    TRISBbits.TRISB4 = 1;   //PB2 as input
    CNPU1bits.CN1PUE = 1;   //Setting pull-up resistor for PB2
    CNEN1bits.CN1IE = 1;    //Enabling interrupt for PB2
    
    TRISAbits.TRISA4 = 1;   //PB3 as input
    CNPU1bits.CN0PUE = 1;   //Setting pull-up resistor for PB3
    CNEN1bits.CN0IE = 1;    //Enabling interrupt for PB3 
    
    IPC4bits.CNIP = 6;      //Setting CN interrupt priority
    IFS1bits.CNIF = 0;      //Clearing CN interrupt flag
    IEC1bits.CNIE = 1;      //Enabling CN interrupt

    
    //T2CON configuration for debounce
    T2CONbits.T32 = 0;      //Operate Timer2 (and Timer3) as 16 bit timers
    T2CONbits.TCKPS = 0;    //Set prescaler to 1:1
    T2CONbits.TCS = 0;      //Use internal clock
    T2CONbits.TSIDL = 0;    //Operate in idle mode
    IPC1bits.T2IP = 2;      //Setting priority for Timer2 interrupt
    IFS0bits.T2IF = 0;      //Clear Timer2 interrupt flag
    IEC0bits.T2IE = 1;      //Enable Timer2 interrupt
    PR2 = 25000;            //Wait for 0.1 seconds after a CN interrupt to read inputs
    TMR2 = 0;
    T2CONbits.TON = 0;      //Do not start Timer2 yet
    
    //T3CON configuration for long press notification
    T3CONbits.TSIDL = 0;   // Continue operation in Idle mode
    T3CONbits.TCS   = 0;   // Use internal clock (
    T3CONbits.TCKPS = 2;   // Set prescaler to 1:64
    IPC2bits.T3IP = 2;     // Setting priority for Timer3 interrupt
    IFS0bits.T3IF = 0;     // Clear Timer3 interrupt flag
    IEC0bits.T3IE = 1;     // Enable Timer3 interrupt
    PR3 = 11718;           // PR3 set to measure 3s using 1:64 prescaler
    TMR3 = 0;              // Reset Timer3 counter
    T3CONbits.TON   = 0;   // Do not start Timer3 yet
    
    //T1CON configuration for update frequency when setting timer, countdown timing, and LED blinking
    T1CONbits.TSIDL = 0;   // Continue operation in Idle mode
    T1CONbits.TCS   = 0;   // Use internal clock (
    T1CONbits.TCKPS = 1;   // Set prescaler to 1:8
    IPC0bits.T1IP = 2;     // Setting priority for Timer1 interrupt
    IFS0bits.T1IF = 0;     // Clear Timer1 interrupt flag
    IEC0bits.T1IE = 1;     // Enable Timer1 interrupt
    PR1 = TIME_UPDATE_DELAY;            // PR1 set to measure 0.75s using 1:8 prescaler
    TMR1 = 0;              // Reset Timer1 counter
    T1CONbits.TON = 0;     // Do not start Timer1 yet
}

//Function that uses previous and current button states to set global button flags
void IOcheck(void)
{   
    //If PB1 was not pressed and is now pressed
    if (PB1_state.prev_state == 0 && PB1_state.curr_state == 1) {
        PB1_pressed = 1;        //Set PB1_pressed flag
        PB1_released = 0;       //Clear PB1_released flag
        PB1_state.long_wait = 1;    //Set flag to see if PB1 will be a long press
    }
    
    //If PB1 was pressed and is now not pressed
    else if (PB1_state.prev_state == 1 && PB1_state.curr_state == 0) {
        PB1_pressed = 0;        //Clear PB1_pressed flag
        PB1_released = 1;       //Set PB1_released flag
        PB1_state.long_wait = 0;        //Clear flag to see if PB1 will be a long press
        PB1_state.long_detected = 0;    //Clear PB1 long press detected flag
    }
    
    //If PB1 was pressed and is still pressed
    else if (PB1_state.prev_state == 1 && PB1_state.curr_state == 1) {
        PB1_pressed = 1;    //PB1_pressed flag should still be set
        PB1_released = 0;   //PB1_released flag should be cleared
        
        if (PB1_state.long_detected) {      //If a previous long press on PB1 was detected
            PB1_state.long_wait = 1;        //Set flag again to see if PB1 will be another long press
            PB1_state.long_detected = 0;    //Clear previous long press detected flag
        }
    }
    
    //If PB1 was not pressed and is still not pressed
    else {
        PB1_pressed = 0;    //PB1_pressed flag should not be set
        PB1_released = 0;   //PB1_released flag should not be set
        PB1_state.long_wait = 0;        //Should not be waiting to see if PB1 will be a long press
        PB1_state.long_detected = 0;    //No reason to detect a long press on PB1
    }
    
    //This logic for PB2 is the same as for PB1
    if (PB2_state.prev_state == 0 && PB2_state.curr_state == 1) {
        PB2_pressed = 1;
        PB2_released = 0;
        PB2_state.long_wait = 1;
    }
    else if (PB2_state.prev_state == 1 && PB2_state.curr_state == 0) {
        PB2_pressed = 0;
        PB2_released = 1;
        PB2_state.long_wait = 0;
        PB2_state.long_detected = 0;
    }
    else if (PB2_state.prev_state == 1 && PB2_state.curr_state == 1) {
        PB2_pressed = 1;
        PB2_released = 0;
        
        if (PB2_state.long_detected) {
            PB2_state.long_wait = 1;
            PB2_state.long_detected = 0;
        }
    }
    else {
        PB2_pressed = 0;
        PB2_released = 0;
        PB2_state.long_wait = 0;
        PB2_state.long_detected = 0;
    }
    
    //This logic for PB3 is the same as for PB1
    if (PB3_state.prev_state == 0 && PB3_state.curr_state == 1) {
        PB3_pressed = 1;
        PB3_released = 0;
        PB3_state.long_wait = 1;
    }
    else if (PB3_state.prev_state == 1 && PB3_state.curr_state == 0) {
        PB3_pressed = 0;
        PB3_released = 1;
        PB3_state.long_wait = 0;
        PB3_state.long_detected = 0;
    }
    else if (PB3_state.prev_state == 1 && PB3_state.curr_state == 1) {
        PB3_pressed = 1;
        PB3_released = 0;
        
        if (PB3_state.long_detected) {
            PB3_state.long_wait = 1;
            PB3_state.long_detected = 0;
        }  
    }
    else {
        PB3_pressed = 0;
        PB3_released = 0;
        PB3_state.long_wait = 0;
        PB3_state.long_detected = 0;
    }
    
    //If PBs need to see if they will be a long press
    if (PB1_state.long_wait || PB2_state.long_wait || PB3_state.long_wait) {
        TMR3 = 0;
        T3CONbits.TON = 1;  //Start Timer3 (measures 3s)
    }
    
    //If no PBs need to see if they will be a long press
    if (!PB1_state.long_wait && !PB2_state.long_wait && !PB3_state.long_wait && T2CONbits.TON == 1) {
        TMR3 = 0;
        T3CONbits.TON = 0;  //Turn Timer3 off
    }
}
