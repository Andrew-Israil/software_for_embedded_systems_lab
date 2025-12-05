/*INCLUDES *******************************************************************/
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "ses_led.h"
#include "util/atomic.h"

/* DEFINES & MACROS **********************************************************/
#define TIMER5_CYC_FOR_HALFSEC    31249
#define TIMER5_MAX_INSEC          0.5 // gate time for frequency counting
#define PULSES_FOR_ONE_REV        2
#define ARRAY_SIZE                5

static volatile uint16_t RPM;
static volatile uint16_t PulsesCount;
static volatile uint16_t speed[ARRAY_SIZE];
/*FUNCTION DEFINITION *************************************************/

void fanspeed_init(void){
 //enable external interrupt INT0
  EIMSK |= (1<<INT0);
  //select rising edge interrupt
  EICRA |= (1<<ISC00);
  EICRA |= (1<<ISC01);
  //Timer 5 configuration
  TCCR5A &= ~(1<<WGM50); // set CTC mode
  TCCR5A &= ~(1<<WGM51);
  TCCR5B |= (1<<WGM52);
  TCCR5B &= ~(1<<WGM53);
  TCCR5B &= ~(1<<CS50); // set prescaler to 256
  TCCR5B &= ~(1<<CS51);
  TCCR5B |= (1<<CS52);
  TIMSK5 |= (1<<OCIE5A); // set interrupt mask
  TIFR5 |= (1<<OCF5A); // clear flag
  OCR5A = TIMER5_CYC_FOR_HALFSEC;
  //red led inititialisation for malfucntion
  led_redInit();
  led_yellowInit();
}

uint16_t fanspeed_getRecent(void){
 return RPM;
}

uint16_t fanspeed_getFiltered(void){
  uint16_t localSpeed[ARRAY_SIZE];//get a local copy of the speed array atomically
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
    for(uint8_t i = 0; i < ARRAY_SIZE; ++i){
      localSpeed[i] = speed[i];
    }
  }
  for(uint8_t i = 0; i<ARRAY_SIZE; ++i) { // sorting the local array in ascending order
    for(uint8_t j = i+1; j < ARRAY_SIZE; ++j){
         if(localSpeed[i] > localSpeed[j]) {
            uint16_t temp =  localSpeed[i];
            localSpeed[i] = localSpeed[j];
            localSpeed[j] = temp;
          }
    }
  }
  if(ARRAY_SIZE % 2){
    return localSpeed[ARRAY_SIZE/2]; //return the middle element if odd array size
  }else{
    return (localSpeed[ARRAY_SIZE/2] +  localSpeed[(ARRAY_SIZE/2)-1])/2;//return the average of the 2 middle elements if even array size
  }
}

ISR(INT0_vect){
  if(! PulsesCount){
   //TCNT5 = 0;    // restart timer after first detected pulse
   PulsesCount++;
  }else{
   PulsesCount++;
  }
  led_yellowToggle();
}

ISR(TIMER5_COMPA_vect){
  static uint8_t index = 0;
  if(! PulsesCount){
    RPM = 0;
    led_redOn();
  }else{
    RPM = ((PulsesCount*60)/(PULSES_FOR_ONE_REV*TIMER5_MAX_INSEC)); // *60 to convert from RPS to RPM
    PulsesCount = 0;
    speed[index] = RPM;
    if(index < (ARRAY_SIZE-1)){ //check if last index is reached before updating it for next write 
      index++;
    }else{
      index = 0;
    }
  }
}