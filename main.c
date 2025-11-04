/*
 * File:   main.c
 * Author: Aidan Javer, Jason Nguyen, Tiffany Pham
 *
 * Created on October 20, 2025, 2:06 PM
 */

// FBS
#pragma config BWRP = OFF               // Table Write Protect Boot (Boot segment may be written)
#pragma config BSS = OFF                // Boot segment Protect (No boot program Flash segment)

// FGS
#pragma config GWRP = OFF               // General Segment Code Flash Write Protection bit (General segment may be written)
#pragma config GCP = OFF                // General Segment Code Flash Code Protection bit (No protection)

// FOSCSEL
#pragma config FNOSC = FRC              // Oscillator Select (Fast RC oscillator (FRC))
#pragma config IESO = OFF               // Internal External Switch Over bit (Internal External Switchover mode disabled (Two-Speed Start-up disabled))

// FOSC
#pragma config POSCMOD = NONE           // Primary Oscillator Configuration bits (Primary oscillator disabled)
#pragma config OSCIOFNC = ON            // CLKO Enable Configuration bit (CLKO output disabled; pin functions as port I/O)
#pragma config POSCFREQ = HS            // Primary Oscillator Frequency Range Configuration bits (Primary oscillator/external clock input frequency greater than 8 MHz)
#pragma config SOSCSEL = SOSCHP         // SOSC Power Selection Configuration bits (Secondary oscillator configured for high-power operation)
#pragma config FCKSM = CSECMD           // Clock Switching and Monitor Selection (Clock switching is enabled, Fail-Safe Clock Monitor is disabled)

// FWDT
#pragma config WDTPS = PS32768          // Watchdog Timer Postscale Select bits (1:32,768)
#pragma config FWPSA = PR128            // WDT Prescaler (WDT prescaler ratio of 1:128)
#pragma config WINDIS = OFF             // Windowed Watchdog Timer Disable bit (Standard WDT selected; windowed WDT disabled)
#pragma config FWDTEN = OFF             // Watchdog Timer Enable bit (WDT disabled (control is placed on the SWDTEN bit))

// FPOR
#pragma config BOREN = BOR3             // Brown-out Reset Enable bits (Brown-out Reset enabled in hardware; SBOREN bit disabled)
#pragma config PWRTEN = ON              // Power-up Timer Enable bit (PWRT enabled)
#pragma config I2C1SEL = PRI            // Alternate I2C1 Pin Mapping bit (Default location for SCL1/SDA1 pins)
#pragma config BORV = V18               // Brown-out Reset Voltage bits (Brown-out Reset set to lowest voltage (1.8V))
#pragma config MCLRE = ON               // MCLR Pin Enable bit (MCLR pin enabled; RA5 input pin disabled)

// FICD
#pragma config ICS = PGx2               // ICD Pin Placement Select bits (PGC2/PGD2 are used for programming and debugging the device)

// FDS
#pragma config DSWDTPS = DSWDTPSF       // Deep Sleep Watchdog Timer Postscale Select bits (1:2,147,483,648 (25.7 Days))
#pragma config DSWDTOSC = LPRC          // DSWDT Reference Clock Select bit (DSWDT uses LPRC as reference clock)
#pragma config RTCOSC = SOSC            // RTCC Reference Clock Select bit (RTCC uses SOSC as reference clock)
#pragma config DSBOREN = ON             // Deep Sleep Zero-Power BOR Enable bit (Deep Sleep BOR enabled in Deep Sleep)
#pragma config DSWDTEN = ON             // Deep Sleep Watchdog Timer Enable bit (DSWDT enabled)

// #pragma config statements should precede project file includes.

#include <xc.h>
#include <p24F16KA101.h>
#include "clkChange.h"
#include "UART2.h"
#include "IOs.h"
#include "Timer.h"

typedef enum {          //ENUM states for FSM
    STATE_SET,          //General set state for all states related to setting the alarm
    STATE_INC_SEC,
    STATE_DEC_SEC,
    STATE_INC_MIN,
    STATE_DEC_MIN,
    STATE_ON,
    STATE_PAUSE,
    STATE_ALARM
} timer_state;

timer_state state = STATE_SET;      //Initial state of the alarm

volatile uint16_t PB1_pressed = 0;      //Flag indicating if PB1 has been pressed
volatile uint16_t PB2_pressed = 0;      //Flag indicating if PB2 has been pressed
volatile uint16_t PB3_pressed = 0;      //Flag indicating if PB3 has been pressed
volatile uint16_t PB1_released = 0;      //Flag indicating if PB1 has been released
volatile uint16_t PB2_released = 0;      //Flag indicating if PB2 has been released
volatile uint16_t PB3_released = 0;      //Flag indicating if PB3 has been released

volatile button_state PB1_state;        //Global PB1_state (struct is defined in IOs.h) to keep track of previous and current states of PB1
volatile button_state PB2_state;        //Global PB2_state
volatile button_state PB3_state;        //Global PB3 state

volatile uint16_t button_capture = 0;   //Flag indicating if wait time has passed to read multiple button presses
volatile uint16_t state_change = 0;     //Flag used in the do-while loop to ensure that the new state is entered before going into Idle
volatile uint16_t enter_state = 0;      //Flag to indicate that the FSM has entered the new state for the first time from another state
volatile uint16_t reset_flag = 0;       //Flag to indicate that the timer has been reset in STATE_SET

volatile uint16_t clear_flag = 0;       //Flag to indicate that the timer has been cleared from either while running or while paused
volatile uint16_t time_update_flag = 0;     //Flag to indicate that the user has changed the set time so display should be updated

extern volatile uint16_t seconds;
extern volatile uint16_t minutes;
extern volatile uint16_t alarm_flag;        //Flag to indicate that the timer has run out so alarm should go off
extern volatile uint16_t timer_zero;        //Flag to indicate that the timer is at 00:00
extern volatile uint16_t inc_by_five;       //Flag to indicate that the seconds should be incrementing by 5 (set in Timer.c)
extern volatile uint16_t sec_inc_count;     //Counter for how long the seconds have been incrementing by 1 (set in Timer.c)

int main(void) {    
    AD1PCFG = 0xFFFF; /* keep this line as it sets I/O pins that can also be analog to be digital */
    
    newClk(500);    //Set CLK to 500kHz
    InitUART2();    //Initialize UART
    IOinit();       //Initialize IO pins and timers
    
    //Initializing the initial state of PB1
    PB1_state.prev_state = !PB1;
    PB1_state.curr_state = !PB1;
    PB1_state.long_wait = 0;
    PB1_state.long_detected = 0;
    
    //Initializing the initial state of PB2
    PB2_state.prev_state = !PB2;
    PB2_state.curr_state = !PB2;
    PB2_state.long_wait = 0;
    PB2_state.long_detected = 0;
    
    //Initializing the initial state of PB3
    PB3_state.prev_state = !PB3;
    PB3_state.curr_state = !PB3;
    PB3_state.long_wait = 0;
    PB3_state.long_detected = 0;
    
    //Initial display on the terminal should be the SET message
    Disp2String("\033[2K\rSET 00m : 00s");   //Initial message on startup (\033[2K is the ANSI code to clear the line on the terminal)
    while(1) {
        Idle();     //Putting CPU into idle - Until interrupt takes it out of idle
        if (button_capture) {       //Check IOs after finished waiting for simultaneous button presses
            button_capture = 0;     //Clear button_capture flag
            IOcheck();              //Uses internal button states to set global button state flags
        }
        
        do {
            state_change = 0;       //Clearing the state_change flag at the beginning so it only loops once after changing states
            
            switch(state) {
                case STATE_SET:
                    alarm_flag = 0;     //Clearing any alarm flag that has been set
                    if (reset_flag)         //Clearing any reset flags if the timer has been reset using PB1 and PB2
                        reset_flag = 0;

                    //The !PB3_pressed differentiates between holding all three PBs down to display the ENSF460 message and a long press of PB1 and PB2 to reset the timer
                    //!enter_state ensures that you cannot reset the timer immediately on entering the SET state
                    if (PB1_state.long_detected && PB2_state.long_detected 
                        && !PB3_pressed && !enter_state) {
                        PB1_state.long_detected = 0;    //Clear the long_detected flag for PB1
                        PB2_state.long_detected = 0;    //Clear the long_detected flag for PB2
                        reset_flag = 1;             //Set the reset flag
                        reset();                    //Reset the timer to 00:00
                        print_update();             //Print the new time to the terminal
                    }
                    
                    //!timer_zero ensures that the user cannot start the timer if it is 00:00
                    //Using the global PBx_released flags ensures that the timer is started upon release of PB1 and PB2 instead of immediately after they have been pressed
                    //!reset_flag ensures that the timer cannot be started if PB1 and PB2 have been held long enough to reset the timer
                    else if (PB1_released && PB2_released && !PB3_released 
                            && !timer_zero && !enter_state && !reset_flag) {

                        state = STATE_ON;   //Start the timer (in STATE_ON)
                        state_change = 1;   //Ensures that the new state will be displayed on the terminal instead of just change states internally
                        enter_state = 1;    //FSM will be entering STATE_ON for the first time from STATE_SET so we must set enter_state flag
                    }
                    
                    //If only PB1 is pressed and STATE_SET has not been entered for the first time
                    else if (PB1_pressed && !PB2_pressed && !PB3_pressed && !enter_state) {
                        state = STATE_INC_SEC;  //Increment seconds
                        state_change = 1;
                    }
                    
                    //If only PB2 is pressed and STATE_SET has not been entered for the first time
                    else if (!PB1_pressed && PB2_pressed &&!PB3_pressed && !enter_state) {
                        state = STATE_INC_MIN;  //Increment minutes
                        state_change = 1;
                    }
                    
                    //If only PB1 and PB3 are pressed and STATE_SET has not been entered for the first time
                    else if (PB1_pressed &&!PB2_pressed && PB3_pressed && !enter_state) {
                        state = STATE_DEC_SEC;  //Decrement seconds
                        state_change = 1;
                    }
                    
                    //If only PB2 and PB3 are pressed and STATE_SET has not been entered for the first time
                    else if (!PB1_pressed && PB2_pressed && PB3_pressed && !enter_state) {
                        state = STATE_DEC_MIN;  //Decrement minutes
                        state_change = 1;
                    }
                    
                    //If all PBs are pressed and STATE_SET has not been entered for the first time
                    else if (PB1_pressed && PB2_pressed && PB3_pressed && !enter_state) {                
                        Disp2String("\033[2K\r2025 ENSF 460 L02 - Group 11");   //Display this message to the terminal instead of the time
                    }
                    
                    //If no PBs are being pressed or if only PB3 is pressed
                    //This is the only option if STATE_SET is being entered for the first time from another state
                    else {
                        if (enter_state) {
                            enter_state = 0;    //Clear the enter_state flag after STATE_SET has been entered for the first time
                            timer_zero = 1;     //Since STATE_SET is being entered for the first time, timer must be at 00:00
                        }
                        print_update();     //Print the SET message to the terminal
                    }
                    break;

                case STATE_INC_SEC:
                    //If only PB1 is pressed
                    if (PB1_pressed && !PB2_pressed && !PB3_pressed) {
                        if (!T1CONbits.TON) {
                            T1CONbits.TON = 1;      //Start Timer1 to set the frequency at which the seconds are incremented (uses initial PR1 value in IOinit())
                        }
                        
                        if (time_update_flag) {     //If it is time to update the display
                            time_update_flag = 0;   //Clear the update flag
                            increment_seconds();    //increment the seconds
                            print_update();         //Print the new time to the terminal
                        }
                    }
                    
                    //On any PB change, exit state and return to STATE_SET
                    else {
                        T1CONbits.TON = 0;      //Turn off Timer1 so that there are no unnecessary interrupts
                        TMR1 = 0;
                        inc_by_five = 0;        //When exiting state, reset flag so that it increments by 1 next time
                        sec_inc_count = 0;      //When exiting state, reset increment by 1 counter so that Timer.c does not set the inc_by_five flag immediately 
                        time_update_flag = 0;   //Clear the update flag so there are no more unnecessary UART messages
                        state = STATE_SET;      //Change to STATE_SET
                        state_change = 1;
                    }
                    break;
                    
                case STATE_INC_MIN:     //State logic is similar to STATE_INC_SEC
                    //If only PB2 is pressed
                    if (!PB1_pressed && PB2_pressed &&!PB3_pressed) {
                        if (!T1CONbits.TON) {
                            T1CONbits.TON = 1;
                        }
                        
                        if (time_update_flag) {
                            time_update_flag = 0;
                            increment_minutes();
                            print_update();
                        }
                    }
                    else {
                        T1CONbits.TON = 0;
                        TMR1 = 0;
                        time_update_flag = 0;
                        state = STATE_SET;
                        state_change = 1;
                    }
                    break;
                    
                case STATE_DEC_SEC:     //State logic is similar to STATE_INC_SEC
                    //If only PB1 and PB3 are pressed
                    if (PB1_pressed &&!PB2_pressed && PB3_pressed) {
                        if (!T1CONbits.TON) {
                            T1CONbits.TON = 1;
                        }
                        
                        if (time_update_flag) {
                            time_update_flag = 0;
                            decrement_seconds();
                            print_update();
                        }
                    }
                    else {
                        T1CONbits.TON = 0;
                        TMR1 = 0;
                        time_update_flag = 0;
                        state = STATE_SET;
                        state_change = 1;
                    }
                    break;
                    
                case STATE_DEC_MIN:     //State logic is similar to STATE_INC_SEC
                    //If only PB2 and PB3 are pressed
                    if (!PB1_pressed && PB2_pressed && PB3_pressed) {
                        if (!T1CONbits.TON) {
                            T1CONbits.TON = 1;
                        }
                        
                        if (time_update_flag) {
                            time_update_flag = 0;
                            decrement_minutes();
                            print_update();
                        }
                    }
                    else {
                        T1CONbits.TON = 0;
                        TMR1 = 0;
                        time_update_flag = 0;
                        state = STATE_SET;
                        state_change = 1;
                    }
                    break;

                case STATE_ON:      //State for when the timer has started
                    if (enter_state) {      //If entering the state for the first time from STATE_SET
                        enter_state = 0;    //Clear flag
                        PR1 = ONE_SEC_DELAY;    //Change the PR1 value to measure 1 second
                        TMR1 = 0;
                        clear_flag = 0;
                    }
                    
                    if (!T1CONbits.TON) {
                        T1CONbits.TON = 1;      //Start Timer1
                    }
                    if (time_update_flag) {     //If it is time to update the time display on the terminal
                        time_update_flag = 0;   //Clear flag
                        countdown();            //Decrement time by 1 second and print the new time to the terminal
                    }

                    if (PB3_state.long_detected) {      //If PB3 has been held for >3s
                        PB3_state.long_detected = 0;
                        T1CONbits.TON = 0;      //Stop generating interrupts every 1s
                        time_update_flag = 0;   //Clear display update flag
                        TMR1 = 0;
                        PR1 = TIME_UPDATE_DELAY;    //Reset the PR1 value to the update frequency for setting the time
                        LED1 = 0;               //Turn off LED1
                        LED2 = 0;               //Turn off LED2

                        clear();                //Clear the timer back to 00:00
                        clear_flag = 1;         //Set clear_flag so that FMS does not enter STATE_PAUSE upon release of PB3
                        state = STATE_SET;      //Change state to STATE_SET
                    }
                    
                    if (PB3_released && !clear_flag) {      //If short press of PB3 (<3s)
                        state = STATE_PAUSE;                //Enter STATE_PAUSE
                        PB3_released = 0;       //Clear the PB3_released flag so that FSM does not immediately enter back into STATE_ON
                        PB3_state.prev_state = PB3_state.curr_state;    //Required to ensure that IOcheck()) does not reset PB3_released == 1)
                        
                        state_change = 1;   //Change states immediately
                        enter_state = 1;    //FSM will be entering STATE_SET for the first time from STATE_ON so must set enter_state flag
                    }
                    else if (PB3_released && clear_flag) {      //If PB3 has been released and timer has been cleared
                        clear_flag = 0;         //Clear the flag
                        state = STATE_SET;      //Change state to STATE_SET
                        state_change = 1;       //Setting state_change flag here instead after a long press has been detected ensures that the CLR message will be displayed until user releases PB3
                        enter_state = 1;
                    }
                    
                    if (alarm_flag) {           //If time has reached 00:00 and alarm flag has been set
                        alarm_flag = 0;         //Clear alarm flag
                        state = STATE_ALARM;    //Change state to STATE_ALARM
                        state_change = 1;
                        enter_state = 1;
                    }
                    break;

                case STATE_PAUSE:
                    T1CONbits.TON = 0;      //Turn off Timer1 to stop decrementing timer and causing unnecessary interrupts
                    LED1 = 0;               //Turn off LED1
                    print_paused();         //Print PAUSED message
                    time_update_flag = 0;   //Clear any flags to update the time/UART           
                    
                    //This if-block logic is similar to the long PB3 logic in STATE_ON
                    if (PB3_state.long_detected) {      //If a long PB3 press has been detected
                        PB3_state.long_detected = 0;    //Clear th long_detected flag on PB3
                        T1CONbits.TON = 0;
                        time_update_flag = 0;       //Clear update_flags so there are no unnecessary UART updates
                        TMR1 = 0;
                        PR1 = TIME_UPDATE_DELAY;    //Reset PR1 to the update frequency for setting the timer
                        LED1 = 0;   //Turn LED1 off
                        LED2 = 0;   //Turn LED2 off

                        clear();    //Clear the timer back to 00:00
                        clear_flag = 1;     //Set clear flag so that FSM does not enter STATE_ON when PB3 is released
                        state = STATE_SET;  //Change state to STATE_SET
                    }
                    
                    if (PB3_released && !clear_flag) {      //If short PB3 press is detected and timer has not been cleared
                        PB3_released = 0;
                        PB3_state.prev_state = PB3_state.curr_state;    //Required to ensure that IOcheck()) does not reset PB3_released == 1)
                        
                        state = STATE_ON;   //Change state to STATE_ON
                        state_change = 1;
                    }
                    else if (PB3_released && clear_flag) {      //If PB3 has been released and the timer has been cleared
                        clear_flag = 0;     //Clear the clear flag
                        state = STATE_SET;  //Change to STATE_SET
                        state_change = 1;   //Setting state_change flag here instead of earlier allows the CLR message to be displayed until PB3 is released
                        enter_state = 1;
                    }             
                    break;

                case STATE_ALARM:       //State for when the timer has reached 00:00 and the alarm has gone off
                    if (enter_state) {      //If entering this state for the first time from STATE_ON
                        enter_state = 0;    //Clear flag
                        reset();            //Reset the alarm to 00:00
                        print_alarm();      //Print the FIN ... ALARM statement
                    }
                    
                    TMR1 = 0;       //Reset TMR1 to 0
                    PR1 = ALARM_BLINK_DELAY;    //Set PR1 to the fast blink rate for LED2
                    LED1 = 1;   //LED1 stays on
                    
                    if (PB1_pressed || PB2_pressed) {       //Pressing PB1 or PB2 returns to STATE_SET
                        PB1_pressed = PB2_pressed = 0;
                        T1CONbits.TON = 0;      //Turn off Timer1 so that LED2 stops blinking
                        PR1 = TIME_UPDATE_DELAY;    //Reset PR1 to the update frequency for setting the timer
                        TMR1 = 0;
                        LED1 = 0;       //Turn LED1 off
                        LED2 = 0;       //Turn LED2 off
                        alarm_flag = 0;     //Clear alarm flag (set in Timer.c countdown() function)
                        state = STATE_SET;  //Change state to STATE_SET
                        state_change = 1;   //Changing states so must set state_change flag so that the loop is continued for 1 iteration so that the display is updated accordingly
                        enter_state = 1;    //Entering STATE_SET for the first time from STATE_ALARM so must set enter_state flag
                    }
                    break;
            };
            
        } while(state_change);      //Setting state_change=1 when changing states allows the loop to run once more which updates the states on the terminal display instead of just changing states internally
    }
    
    return 0;
}


// Timer1 interrupt subroutine - Used for the update frequency when setting the time, as well as counting down the timer, and blinking the LEDs
void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void){
    IFS0bits.T1IF = 0;
    
    if (state == STATE_ON) {    //In STATE_ON PR1 = 1s, used to countdown and blink LED1
        LED1 = !LED1;
    }
    else if  (state == STATE_ALARM) {   //In STATE_ALARM PR1 = 0.1s, used to blink LED2
        LED2 = !LED2;
    }
    if (state != STATE_ALARM || state != STATE_PAUSE){      //In STATE_INC_X, STATE_DEC_X and STATE_ON PR1 = 0.75s used to set the update frequency as the user is setting the timer
        time_update_flag = 1;
    }
}

// Timer2 interrupt subroutine - Used as a debounce for PBx input (PR2 = 0.1s), any PBx signal must be stable for at least 0.1s before being considered valid
void __attribute__((interrupt, no_auto_psv)) _T2Interrupt(void){
    IFS0bits.T2IF = 0;          //Clear Timer2 interrupt flag
    T2CONbits.TON = 0;          //Turn off Timer2
    TMR2 = 0;
    
    PB1_state.prev_state = PB1_state.curr_state;    //Updating previous button states
    PB2_state.prev_state = PB2_state.curr_state;
    PB3_state.prev_state = PB3_state.curr_state;
    
    PB1_state.curr_state = !PB1;    //Update current button states
    PB2_state.curr_state = !PB2;    
    PB3_state.curr_state = !PB3;    
    
    button_capture = 1;         //Set button capture delay flag so that IOcheck() can be run
}

// Timer3 interrupt subroutine - Used to capture long button presses (>3s)
void __attribute__((interrupt, no_auto_psv)) _T3Interrupt(void){
    IFS0bits.T3IF = 0;  //Clear Timer3 interrupt flag
    T3CONbits.TON = 0;  //Turn off Timer3
    TMR3 = 0;
    
    if (PB1_state.long_wait) {          //If PB1 is waiting to see if it has been held for long enough
        PB1_state.long_wait = 0;        //Clear waiting flag
        PB1_state.long_detected = 1;    //Set long press flag
    }
    if (PB2_state.long_wait) {          //If PB2 is waiting to see if it has been held for long enough
        PB2_state.long_wait = 0;        //Clear waiting flag
        PB2_state.long_detected = 1;    //Set long press flag
    }
    if (PB3_state.long_wait) {          //If PB3 is waiting to see if it has been held for long enough
        PB3_state.long_wait = 0;        //Clear waiting flag
        PB3_state.long_detected = 1;    //Set long press flag
    }
}

//CN interrupt subroutine
void __attribute__((interrupt, no_auto_psv)) _CNInterrupt(void){
    IFS1bits.CNIF = 0;      //Clear CN interrupt flag
    T2CONbits.TON = 0;      //Turning OFF Timer2 on every CN interrupt ensures that any button signal must be stable for at least 0.1 seconds before it is considered valid
    TMR2 = 0;
    T2CONbits.TON = 1;      //Turn on Timer2 (used for debounce)
      
    button_capture = 0;     //Clear button capture delay flag
}

