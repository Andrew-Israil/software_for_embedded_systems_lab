/* INCLUDES ******************************************************************/
#include <stdlib.h>
#include <avr/interrupt.h>
#include "ses_timer.h"

/* DEFINES & MACROS **********************************************************/
#define TIMER1_CYC_FOR_5MILLISEC  1249  //TODO
#define TIMER2_CYC_FOR_1MILLISEC  249	//TODO 

static volatile pTimerCallback ptrtimer2_callback;
static volatile pTimerCallback ptrtimer1_callback;
/*FUNCTION DEFINITION ********************************************************/
void timer2_setCallback(pTimerCallback cb) {
	ptrtimer2_callback = cb;
}

void timer2_start() {
	TCCR2A &= ~(1<<WGM20); // set CTC mode
	TCCR2A |= (1<<WGM21);
	TCCR2B &= ~(1<<CS20); // set prescaler to 64
	TCCR2B &= ~(1<<CS21);
	TCCR2B |= (1<<CS22);
	TIMSK2 |= (1<<OCIE2A); // set interrupt mask
	TIFR2 |= (1<<OCF2A); // clear flag
	OCR2A = TIMER2_CYC_FOR_1MILLISEC;
}


void timer2_stop() {
    TCCR2B &= ~(1<<CS20); // set prescaler to 0
	TCCR2B &= ~(1<<CS21);
	TCCR2B &= ~(1<<CS22);
}

void timer1_setCallback(pTimerCallback cb) {
	ptrtimer1_callback = cb;
}


void timer1_start() {
	TCCR1A &= ~(1<<WGM10); // set CTC mode
	TCCR1A &= ~(1<<WGM11);
	TCCR1B |= (1<<WGM12);
	TCCR1B &= ~(1<<WGM13);
	TCCR1B |= (1<<CS10); // set prescaler to 64
	TCCR1B |= (1<<CS11);
	TCCR1B &= ~(1<<CS12);
	TIMSK1 |= (1<<OCIE1A); // set interrupt mask
	TIFR1 |= (1<<OCF1A); // clear flag
	OCR1A = TIMER1_CYC_FOR_5MILLISEC;
}


void timer1_stop() {
	TCCR1B &= ~(1<<CS20); // set prescaler to 0
	TCCR1B &= ~(1<<CS21);
	TCCR1B &= ~(1<<CS22);
}

ISR(TIMER1_COMPA_vect) {
	if((TIMSK1 & (1<<OCIE1A)) && ptrtimer1_callback != NULL){
	   ptrtimer1_callback();
   }
}

ISR(TIMER2_COMPA_vect) {
   if((TIMSK2 & (1<<OCIE2A)) && ptrtimer2_callback != NULL){
	   ptrtimer2_callback();
   }
}
