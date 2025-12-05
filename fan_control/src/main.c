#include <avr/io.h>
#include <util/delay.h>
#include "ses_pwm.h"
#include "ses_fanspeed.h"
#include "ses_button.h"
#include "ses_lcd.h"
#include "ses_scheduler.h"
#include <avr/interrupt.h>
#include <stdio.h>
#include <util/delay.h>

#define TEN_PERCENT_DC            25  //(TIMER_MAX*10)/100
#define MAX_PWM                   255
#define DISPLAY_TASK_PERIOD       1000
#define SWEEP_PWM_TASK_PERIOD     10000

task_descriptor_t displayTask;
task_descriptor_t alternatePWM;

uint16_t dc = 0;

//task5_1 and used for PWM sweep in task5_2
void changeFanSpeed(void){
   if((dc + TEN_PERCENT_DC) < MAX_PWM){ // not to exceed max PWM value
    dc += TEN_PERCENT_DC;
   }else{
    dc = 0;
   }
   pwm_setDutyCycle(dc);
}

void testLowestSpeed(void){
  _delay_ms(1200); 
  pwm_setDutyCycle(0);
  lcd_setCursor(1,1);
  fprintf(lcdout,"Lowest RPM %d\n",fanspeed_getRecent());
}

void testHighestSpeed(){
  _delay_ms(1200);
  pwm_setDutyCycle(255);
  lcd_setCursor(1,1);
  fprintf(lcdout, "Highest RPM %d\n",fanspeed_getRecent());
}

void displaySpeed(void*ptr){
  lcd_clear();
  lcd_setCursor(0,0);
  fprintf(lcdout, "RPM %d\n",fanspeed_getRecent());
  fprintf(lcdout, "PWM %d\n",dc);
  fprintf(lcdout, "RPM filtered %d",fanspeed_getFiltered());
}

void sweepPWM(void*ptr){
   changeFanSpeed();
}

int main(void) {
   pwm_init();
   button_init(true); 
   button_setJoystickButtonCallback(changeFanSpeed); // for task5_1
   fanspeed_init();
   lcd_init();
   scheduler_init();
   sei();

   displayTask.task = &displaySpeed;
   displayTask.expire = DISPLAY_TASK_PERIOD;
   displayTask.period = DISPLAY_TASK_PERIOD;
   displayTask.execute = 0;
   scheduler_add(&displayTask);

   alternatePWM.task = &sweepPWM;
   alternatePWM.expire = SWEEP_PWM_TASK_PERIOD;
   alternatePWM.period = SWEEP_PWM_TASK_PERIOD;
   alternatePWM.execute = 0;
   scheduler_add(&alternatePWM);

   scheduler_run();
   /*while(1){
    testLowestSpeed();
   testHighestSpeed();
   }*/
}
