#ifndef IOS_H
#define IOS_H

#include <xc.h>

#define PB1 PORTBbits.RB7
#define PB2 PORTBbits.RB4
#define PB3 PORTAbits.RA4

#define LED1 LATBbits.LATB9
#define LED2 LATAbits.LATA6

#define TIME_UPDATE_DELAY 23438     //Rate at which the display updates the time when user is setting the time (750ms)
#define ALARM_BLINK_DELAY 3125      //LED blink rate for when the timer is done (100ms)
#define ONE_SEC_DELAY 31475         //Timer runs slightly faster than 1 second if using the mathematically correct calculation of 31250, 31475 is about 1.007s

extern volatile uint16_t PB1_pressed;   // Using global PB1 flag initiated in main.c to check if PB1 is currently pressed
extern volatile uint16_t PB2_pressed;   // Using global PB2 flag initiated in main.c to check if PB2 is currently pressed
extern volatile uint16_t PB3_pressed;   // Using global PB3 flag initiated in main.c to check if PB3 is currently pressed
extern volatile uint16_t PB1_released;  // Using global PB1 flag initiated in main.c to check if PB1 is currently released
extern volatile uint16_t PB2_released;  // Using global PB2 flag initiated in main.c to check if PB2 is currently released
extern volatile uint16_t PB3_released;  // Using global PB3 flag initiated in main.c to check if PB3 is currently released

typedef struct {            //Structure to keep track of all previous and current buttons states - Used to set global flags for main.c
    uint16_t prev_state;    //Previous state of button
    uint16_t curr_state;    //Current state of button
    uint16_t long_wait;     //Flag to monitor if button will be a long press 
    uint16_t long_detected; //Flag to see if a long press has been detected on button
} button_state;

extern volatile button_state PB1_state;     //Using global PB1_state in main.c
extern volatile button_state PB2_state;     //Using global PB2_state in main.c
extern volatile button_state PB3_state;     //Using global PB3_state in main.c

void IOinit(void);  //Initialization of IO ports
void IOcheck(void); //Checks IO and sets global flags which are used to determine states in FSM

#endif
