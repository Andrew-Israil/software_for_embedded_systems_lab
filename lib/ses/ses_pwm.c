/*INCLUDES *******************************************************************/
#include <avr/io.h>
#include <stdlib.h>
#include "ses_pwm.h"

/* DEFINES & MACROS **********************************************************/
#define TIMER0_CYC_FOR_1MILLISEC  249
#define TIMER_MAX                 255
#define FAN_OUTPUT_DDR            DDRG
#define FAN_OUTPUT_PIN             5

/*FUNCTION DEFINITION *************************************************/
void pwm_init(void){
    PRR0 &= ~(1<<PRTIM0);
    //Fast PWM mode
    TCCR0A |= (1<<WGM00);
    TCCR0A |= (1<<WGM01);
    TCCR0B &= ~(1<<WGM02);
    //Clear OC0B on Compare Match, set OC0B at BOTTOM, (noninverting mode)
    TCCR0A &= ~(1<<COM0A0); 
    TCCR0A &= ~(1<<COM0B0);
    TCCR0A |= (1<<COM0A1);
    TCCR0A |= (1<<COM0B1);
    //set Prescaler to 64
    TCCR0B |= (1<<CS00);
    TCCR0B |= (1<<CS01);
    TCCR0B &= ~(1<<CS02);
    //initial value of OCR0B
    OCR0B = TIMER_MAX;
    //output
    FAN_OUTPUT_DDR |= (1<<FAN_OUTPUT_PIN);
}

void pwm_setDutyCycle(uint8_t dc){
   OCR0B = TIMER_MAX - dc; // to invert the signal as the fan circuit is already inverting it
}