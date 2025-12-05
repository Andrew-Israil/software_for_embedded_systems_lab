#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "ses_button.h"
#include "ses_led.h"
#include "ses_lcd.h"
#include "ses_scheduler.h"
#include "ses_fsm.h"
#include <avr/interrupt.h>
#include "util/atomic.h"

#define TASK_JOYSTICKPRESSED_EXPIRE             5
#define TASK_ROTARYPRESSED_EXPIRE               5
#define TASK_DISPLAY_CLOCK                      1000
#define TASK_CHECKALARM_PERIOD                  1000
#define TASK_REDLED_TOGGLE                      250 //4HZ
#define NUMBER_OF_QUARTERSECOND_IN_FIVE_SECONDS 20 

task_descriptor_t joystickDispatchTask;
task_descriptor_t rotaryDispatchTask;
task_descriptor_t displayClockTask;
task_descriptor_t checkAlarmTask;
task_descriptor_t toggleredled;

Fsm theFsm;
time_t alarm;

/**************Functions decelaration**************************/
fsm_return_status_t alarmActive(Fsm * fsm, const Event * event);
fsm_return_status_t alarmEnabled(Fsm * fsm, const Event * event);
fsm_return_status_t setHourClock(Fsm * fsm, const Event * event);
fsm_return_status_t setMinuteClock(Fsm * fsm, const Event * event);
fsm_return_status_t setHourAlarm(Fsm * fsm, const Event * event);
fsm_return_status_t setMinuteAlarm(Fsm * fsm, const Event * event);
void displayTimeDigits(time_t time);
void displayClockDigits(time_t time);

static void joystickPressedDispatch(void * param) {
 Event e = {.signal = JOYSTICK_PRESSED};
 fsm_dispatch(&theFsm, &e);
}

static void RotaryPressedDispatch(void * param) {
 Event e = {.signal = ROTARY_PRESSED};
 fsm_dispatch(&theFsm, &e);
}

//add the joystickPressedDispatch task to the scheduler when joystick is pressed
void addJoystickTask(){
 joystickDispatchTask.task = &joystickPressedDispatch;
 joystickDispatchTask.expire = TASK_JOYSTICKPRESSED_EXPIRE;
 joystickDispatchTask.period = 0;
 joystickDispatchTask.execute = 0;
 scheduler_add(&joystickDispatchTask);
}

//add the RotaryPressedDispatch task to the scheduler when rotary button is pressed
void addRotaryTask(){
 rotaryDispatchTask.task = &RotaryPressedDispatch;
 rotaryDispatchTask.expire = TASK_ROTARYPRESSED_EXPIRE;
 rotaryDispatchTask.period = 0;
 rotaryDispatchTask.execute = 0;
 scheduler_add(&rotaryDispatchTask);
}

/*display the clock time by passing the system time converted in readable structure to 
the displayClockDigits whoch is converting time into digits, also blinks the green led ebery second as 
this task will have a period of 1 second*/
void displayClock(void*par){
  led_greenOn();
  displayClockDigits(systemTime_to_readable());
  led_greenOff();
}

/*check if alarm time is reached, and if so fires ALARMACTIVE to the fsm by comparing it with the
the system time converted in readable structure*/
void checkAlram(void*par){
time_t time = systemTime_to_readable();
 if(alarm.hour == time.hour && alarm.minute == time.minute){
   Event e = {.signal = ALARMACTIVE};
   fsm_dispatch(&theFsm, &e);
 }
}

/*toggle the red led every quarter second(4HZ) and when function called for 20 times (5 seconds)
fire ROTARY_PRESSED event to the fsm to turn alarm off and return to normal mode*/
void activateAlarm(void*par){
  static counter = 0; // to count the number of times this function is called
  counter++;
  if(counter < NUMBER_OF_QUARTERSECOND_IN_FIVE_SECONDS){ 
   led_redToggle();
  }else{
   counter = 0;
   Event e = {.signal = ROTARY_PRESSED};
   fsm_dispatch(&theFsm, &e);
  }
}

/*normal mode displaying clock and blinking green led when no input(adding display task to scheduler) ,
go to setting alarm hour state when joystick is pressed and go to alarm enabled state and turn yellow led on
when rotary is pressed and alarm is set.
if rotary is pressed but alarm was not set it remains in the same state and display a message to the user*/
fsm_return_status_t running(Fsm * fsm, const Event * event) {
 switch(event->signal) {
  case ENTRY:
   displayClockTask.task = &displayClock;
   displayClockTask.expire = TASK_DISPLAY_CLOCK;
   displayClockTask.period = TASK_DISPLAY_CLOCK;
   displayClockTask.execute = 0;
   scheduler_add(&displayClockTask);
   return RET_HANDLED;

  case JOYSTICK_PRESSED:
   return TRANSITION(setHourAlarm);

  case ROTARY_PRESSED:
   if((alarm.hour || alarm.minute)&& !fsm->isAlarmEnabled){
   fsm->isAlarmEnabled = true;
   led_yellowOn();
   return TRANSITION(alarmEnabled);
   }else{
    fprintf(lcdout,"Alarm Not Set");
    return RET_HANDLED;
   }

  default:
   return RET_IGNORED;
 }
}

/*entered when alarm is enabled add task checking if alarm time is reached and remain in this state if there is no input
when rotary is pressed alarm is disabled and returns to normal mode and stops checking alarm
when alarm time is reched it goes to alarmActive state and stops checking alarm*/
fsm_return_status_t alarmEnabled(Fsm * fsm, const Event * event){
 switch(event->signal) {
  case ENTRY:
   checkAlarmTask.task = &checkAlram;
   checkAlarmTask.expire = TASK_CHECKALARM_PERIOD;
   checkAlarmTask.period = TASK_CHECKALARM_PERIOD;
   checkAlarmTask.execute = 0;
   scheduler_add(&checkAlarmTask);

  case ROTARY_PRESSED:
   fsm->isAlarmEnabled = false;
   led_yellowOff();
   return TRANSITION(running);
  
  case ALARMACTIVE:
   return TRANSITION(alarmActive);

  case EXIT:
   scheduler_remove(&checkAlarmTask);

  default:
   return RET_IGNORED;
 }
}

/*entered when alarm time is reached and then adds toggeling red led task to scheduler
when any button is pressed within 5 seconds it turns off the red led which will turn off after 5 seconds anyway*/
fsm_return_status_t alarmActive(Fsm * fsm, const Event * event){
 switch(event->signal) {   
  case ENTRY:
   toggleredled.task = &activateAlarm;
   toggleredled.expire = TASK_REDLED_TOGGLE;
   toggleredled.period = TASK_REDLED_TOGGLE;
   toggleredled.execute = 0;
   scheduler_add(&toggleredled);

  case ROTARY_PRESSED:
   led_redOff();
   led_yellowOff();
   fsm->isAlarmEnabled = false;
   scheduler_remove(&toggleredled);
   return TRANSITION(running);

  case JOYSTICK_PRESSED:
   led_redOff();
   led_yellowOff();
   fsm->isAlarmEnabled = false;
   scheduler_remove(&toggleredled);
   return TRANSITION(running);

  default:
   return RET_IGNORED;
 }
}

/*initial state allwoing to set the hour of the clock by pressing on the rotary button to increase the hours and update the setting 
display every incerement and goes to the state allowing to set the minutes when joystick is pressed*/
fsm_return_status_t setHourClock(Fsm * fsm, const Event * event){
 switch(event->signal){
  case ENTRY:
   lcd_clear();
   lcd_setCursor(0,0);
   fprintf(lcdout, "HH:MM\n");
   fprintf(lcdout, "Set Clock Time");
   return RET_HANDLED;

  case JOYSTICK_PRESSED:
   return TRANSITION(setMinuteClock);

  case ROTARY_PRESSED:
   if(fsm->timeSet.hour >= 23){
     fsm->timeSet.hour = 0;
   }else{
     fsm->timeSet.hour++;
   }
   displayTimeDigits(fsm->timeSet);
   return RET_HANDLED;

  default:
   return RET_IGNORED;
 }
}

/*state allwoing to set the minutes of the clock by pressing on the rotary button to increase the minutes and update the setting 
display every incerement and goes to the normal mode and sends the set time to the system time when joystick is pressed*/
fsm_return_status_t setMinuteClock(Fsm * fsm, const Event * event){
 switch(event->signal) {
  case JOYSTICK_PRESSED:
   readableTime_to_system(fsm->timeSet);
   return TRANSITION(running);

  case ROTARY_PRESSED:
   if(fsm->timeSet.minute >= 59){
    fsm->timeSet.minute = 0;
   }else{
    fsm->timeSet.minute++;
   }
   displayTimeDigits(fsm->timeSet);
   return RET_HANDLED;

  default:
   return RET_IGNORED;
 }
}

/*state allwoing to set the hour of the alarm by pressing on the rotary button to increase the hours and update the setting 
display every incerement and goes to the state allowing to set the minutes when joystick is pressed*/
fsm_return_status_t setHourAlarm(Fsm * fsm, const Event * event){
 switch(event->signal) {
  case ENTRY:
   scheduler_remove(&displayClockTask); //stop the clock time display and show the alarm time to be set instead
   lcd_clear();
   lcd_setCursor(1,1);
   fprintf(lcdout, "HH:MM\n");
   fprintf(lcdout, "Set Alarm");
   return RET_HANDLED;

  case JOYSTICK_PRESSED:
   return TRANSITION(setMinuteAlarm);

  case ROTARY_PRESSED:
   if(fsm->timeSet.hour >= 23){
    alarm.hour = 0;
   }else{
     alarm.hour++;
   }
   displayTimeDigits(alarm);
   return RET_HANDLED;

  default:
   return RET_IGNORED;
 }
}

/*state allwoing to set the minutes of the alarm by pressing on the rotary button to increase the minutes and update the setting 
display every incerement and goes to the normal mode when joystick is pressed*/
fsm_return_status_t setMinuteAlarm(Fsm * fsm, const Event * event){
 switch(event->signal) {
  case JOYSTICK_PRESSED:
   return TRANSITION(running);

  case ROTARY_PRESSED:
   if(fsm->timeSet.minute >= 59){
    alarm.minute = 0;
   }else{
    alarm.minute++;
   }
   displayTimeDigits(alarm);
   return RET_HANDLED;

  default:
   return RET_IGNORED;
 }
}

//convert readable structure time into didgits format 00:00
void displayTimeDigits(time_t time){
  lcd_clear();
  lcd_setCursor(0,0);
  fprintf(lcdout,"%d%d:%d%d",time.hour/10,time.hour%10,time.minute/10,time.minute%10);
}

//convert readable structure time into didgits format 00:00:00
void displayClockDigits(time_t time){
  lcd_clear();
  lcd_setCursor(0,0);
  fprintf(lcdout,"%d%d:%d%d:%d%d",time.hour/10,time.hour%10,time.minute/10,time.minute%10,time.second/10,time.second%10);
}

int main(void){
sei();
lcd_init();  
button_init(true);
button_setJoystickButtonCallback(addJoystickTask);
button_setRotaryButtonCallback(addRotaryTask);
led_redInit();
led_yellowInit();
led_greenInit();
scheduler_init();

fsm_init(&theFsm,setHourClock);

scheduler_run();
}

