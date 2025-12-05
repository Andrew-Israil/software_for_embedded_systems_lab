#include <avr/io.h>
#include <stdio.h>
#include "ses_button.h"
#include <avr/interrupt.h> // should it be included here?

#define ROTARY_ENCODER_PORT        PORTB
#define ROTARY_ENCODER_PIN         PINB
#define ROTARY_ENCODER_DDR         DDRB
#define ROTARY_ENCODER_BIT         6

#define JOYSTICK_PORT        PORTB
#define JOYSTICK_PIN         PINB
#define JOYSTICK_DDR         DDRB
#define JOYSTICK_BIT         7

#define BUTTON_NUM_DEBOUNCE_CHECKS 5
#define BUTTON_DEBOUNCE_POS_JOYSTICK 0x01
#define BUTTON_DEBOUNCE_POS_ROTARY 0x02

static volatile pButtonCallback ptrbutton_setRotaryButtonCallback;
static volatile pButtonCallback ptrbutton_setJoystickButtonCallback;

/*void button_init(void){
    ROTARY_ENCODER_DDR &= ~(1<<ROTARY_ENCODER_BIT);
    ROTARY_ENCODER_PORT |= (1<<ROTARY_ENCODER_BIT);

    JOYSTICK_DDR &= ~(1<<JOYSTICK_BIT);
    JOYSTICK_PORT |= (1<<JOYSTICK_BIT);

    PCICR |= (1<<PCIE0);
    PCMSK0 |= (1<<JOYSTICK_BIT);
    PCMSK0 |= (1<<ROTARY_ENCODER_BIT);

} */

bool button_isJoystickPressed(void){
  if((JOYSTICK_PIN & (1<<JOYSTICK_BIT))==0){
      return 1;
  }else {
      return 0;
  }
}

bool button_isRotaryPressed(void){
   if((ROTARY_ENCODER_PIN & (1<<ROTARY_ENCODER_BIT))==0){
      return 1;
  }else {
      return 0;
  } 
}

ISR(PCINT0_vect){
 if(button_isJoystickPressed() && (PCMSK0 & (1<<JOYSTICK_BIT)) && ptrbutton_setJoystickButtonCallback != NULL){
   ptrbutton_setJoystickButtonCallback();
 }

 if(button_isRotaryPressed() && (PCMSK0 & (1<<ROTARY_ENCODER_BIT)) && ptrbutton_setRotaryButtonCallback != NULL){
   ptrbutton_setRotaryButtonCallback();
 }
}

void button_setRotaryButtonCallback(pButtonCallback callback){
    ptrbutton_setRotaryButtonCallback = callback;
}

void button_setJoystickButtonCallback(pButtonCallback callback){
    ptrbutton_setJoystickButtonCallback = callback;
}

void button_checkState(){
static uint8_t state[BUTTON_NUM_DEBOUNCE_CHECKS] = { 0 };
static uint8_t index = 0;
static uint8_t debouncedState = 0;
uint8_t lastDebouncedState = debouncedState;
// each bit in every state byte represents one button
state[index] = 0;
if (button_isJoystickPressed()) {
state[index] |= BUTTON_DEBOUNCE_POS_JOYSTICK;
}
if (button_isRotaryPressed()) {
state[index] |= BUTTON_DEBOUNCE_POS_ROTARY;
}
index++;
if (index == BUTTON_NUM_DEBOUNCE_CHECKS) {
index = 0;
}
// init compare value and compare with ALL reads, only if
// we read BUTTON_NUM_DEBOUNCE_CHECKS consistent "1's" in the state
// array, the button at this position is considered pressed
uint8_t j = 0xFF;
for (uint8_t i = 0; i < BUTTON_NUM_DEBOUNCE_CHECKS; i++) {
j = j & state[i];
}
debouncedState = j;
// for joystick
if(((lastDebouncedState & BUTTON_DEBOUNCE_POS_JOYSTICK) == 0) && (debouncedState & BUTTON_DEBOUNCE_POS_JOYSTICK)){
  ptrbutton_setJoystickButtonCallback();
}
//for rotary
if(((lastDebouncedState & BUTTON_DEBOUNCE_POS_ROTARY) == 0) && (debouncedState & BUTTON_DEBOUNCE_POS_ROTARY)){
  ptrbutton_setRotaryButtonCallback();
}
}

void button_init(bool debouncing){
// TODO initialization for both techniques
// (e.g., setting up the DDR register)
ROTARY_ENCODER_DDR &= ~(1<<ROTARY_ENCODER_BIT);
ROTARY_ENCODER_PORT |= (1<<ROTARY_ENCODER_BIT);

JOYSTICK_DDR &= ~(1<<JOYSTICK_BIT);
JOYSTICK_PORT |= (1<<JOYSTICK_BIT);
if (debouncing) {
// TODO initialization for debouncing
timer1_setCallback(button_checkState);
timer1_start();
} else {
// TODO initialization for direct interrupts
// (e.g. setting up the PCICR register)
PCICR |= (1<<PCIE0);
PCMSK0 |= (1<<JOYSTICK_BIT);
PCMSK0 |= (1<<ROTARY_ENCODER_BIT);
}
}