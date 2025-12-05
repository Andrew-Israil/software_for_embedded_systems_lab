#include <avr/io.h>
#include <util/delay.h>
#include "ses_lcd.h"
#include "ses_button.h"
#include "ses_led.h"
#include "ses_timer.h"
#include "ses_scheduler.h"
#include <avr/interrupt.h>
#include <stdio.h>

#define FREQUENCY_HALF_HZ 2000
#define DEBOUNCE_DELAY 5
#define YELLOW_OFF_PERIOD 5000
#define TENTH_OF_SECOND 100

enum color {RED,GREEN,YELLOW};
bool watchFlag = false;
task_descriptor_t taskLedToggle;
enum color ledColor = GREEN;
task_descriptor_t taskDebouncing;
task_descriptor_t taskLedYellowOff;
task_descriptor_t taskStopWatch;

void selectLed(void*color){
 enum color* ledColor = (enum color*)color;
 if((*ledColor)==RED){
     led_redToggle();
 }else if((*ledColor)==GREEN){
     led_greenToggle();
 }else if((*ledColor)==YELLOW){
     led_yellowToggle();
 }
}

void debouceButton(void*ptr){
    button_checkState();
}

void joystickPress(){
led_yellowToggle();
taskLedYellowOff.expire = taskLedYellowOff.period;
}

void yellowOff(void*ptr){
    led_yellowOff();
}

void countTime(void*ptr){
  if(watchFlag){  
static uint8_t tenth = 0;
static uint8_t seconds = 0;
if(tenth == 9){
    tenth = 0;
    seconds++;
}else{
    tenth++;
}
lcd_setCursor(1,1);
fprintf(lcdout, "%d.%d",seconds,tenth);
}
}

void changeFlag(void){
    if(watchFlag){
       watchFlag = false;
    }else{
       watchFlag = true;
    }
}

int main(void) {

 led_greenInit();
 led_yellowInit();
 button_init(true);
 button_setJoystickButtonCallback(joystickPress);
 button_setRotaryButtonCallback(changeFlag);
 lcd_init();
 scheduler_init();
 sei();

taskLedToggle.task = &selectLed;
taskLedToggle.param = &ledColor;
taskLedToggle.expire = FREQUENCY_HALF_HZ;
taskLedToggle.period = FREQUENCY_HALF_HZ;
taskLedToggle.execute = 0;
scheduler_add(&taskLedToggle);

taskDebouncing.task = &debouceButton;
taskDebouncing.expire = DEBOUNCE_DELAY;
taskDebouncing.period = DEBOUNCE_DELAY;
taskDebouncing.execute = 0;
scheduler_add(&taskDebouncing);

taskLedYellowOff.task = &yellowOff;
taskLedYellowOff.expire = YELLOW_OFF_PERIOD;
taskLedYellowOff.period = YELLOW_OFF_PERIOD;
taskLedYellowOff.execute = 0;
scheduler_add(&taskLedYellowOff);

taskStopWatch.task = &countTime;
taskStopWatch.expire = TENTH_OF_SECOND;
taskStopWatch.period = TENTH_OF_SECOND;
taskStopWatch.execute = 0;
scheduler_add(&taskStopWatch);

scheduler_run();

}
