/*INCLUDES *******************************************************************/
#include <stdlib.h>

#include "ses_timer.h"
#include "ses_scheduler.h"
#include "ses_led.h"
#include "util/atomic.h"

/* PRIVATE VARIABLES *********************************************************/

/**
 * We make sure that the list is accessed only within atomic sections
 * protected by a memory barrier --> no volatile necessary
 */
static task_descriptor_t * taskList = NULL;
static system_time_t clockTime;


#define MS_IN_HOUR        1000*60*60
#define MS_IN_MINUTE      1000*60
#define MS_IN_SECOND      1000
#define HOURS_IN_DAY      24
#define MINUTES_IN_HOUR   60
#define SECONDS_IN_MINUTE 60



/*FUNCTION DEFINITION *************************************************/

static void scheduler_update(void) {
    clockTime++;
    task_descriptor_t * currentTask = taskList;
    while(currentTask != NULL){
        if(currentTask->expire>0){
            currentTask->expire--;
            if(!(currentTask->expire)){
                currentTask->execute = 1;
            }
            }
        currentTask = currentTask->next;
    }
}

void scheduler_init() {
    timer2_setCallback(scheduler_update);
    timer2_start();
}

void scheduler_run() {
    while(1){
    task_descriptor_t * currentTask = taskList;
    while(currentTask != NULL){
        if(currentTask->execute){
            currentTask->task(currentTask->param);
            currentTask->expire = currentTask->period;
            currentTask->execute = 0;
          if(!(currentTask->period)){
           task_descriptor_t * removedTask = currentTask;
           currentTask = currentTask->next;
           scheduler_remove(removedTask);
           continue;
          }
        } 
        currentTask = currentTask->next;
    }
  } 
}

bool scheduler_add(task_descriptor_t * toAdd) {
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if(toAdd == NULL){
        return 0;
    }
     if(taskList == NULL){
     taskList = toAdd;
     }else{
      task_descriptor_t * currentTask = taskList;
      while(currentTask->next != NULL){
         if(currentTask->next == toAdd){
             return 0;
         }
        currentTask = currentTask->next;
      }
      currentTask->next = toAdd; 
     }
    return 1;
 }
}

void scheduler_remove(const task_descriptor_t * toRemove) {
   /* if(toRemove == NULL || taskList == NULL){
        return 0;
    } */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    task_descriptor_t * removedTask;  
    task_descriptor_t * currentTask = taskList;
    if(taskList == toRemove){
        removedTask = taskList;
        taskList = taskList->next;
        removedTask->next = NULL;
    }else{
     while(currentTask->next != toRemove){
        currentTask = currentTask->next;
     }
     removedTask = currentTask->next;
     currentTask->next = currentTask->next->next;
     removedTask->next = NULL;
    }
 }
}
//system time getter
system_time_t scheduler_getTime(void){
  return clockTime;
}
//system time setter
void scheduler_setTime(system_time_t time){
  clockTime = time;
}
//convert system time in milliseconds to hours,minutes,seconds and milliseconds
time_t systemTime_to_readable(){
  uint32_t t = clockTime;
  uint32_t h = t/(MS_IN_HOUR);
  t -= h*MS_IN_HOUR;
  uint32_t m = t/(MS_IN_MINUTE);
  t -= m*MS_IN_MINUTE;
  uint32_t s = t/(MS_IN_SECOND);
  t -= s*MS_IN_SECOND;

  time_t time={
    .hour = t%HOURS_IN_DAY,
    .minute = h%MINUTES_IN_HOUR,
    .second = s%SECONDS_IN_MINUTE,
    .milli = t%MS_IN_SECOND
   };
   return time;
}
//convert time from the user to system time
void readableTime_to_system(time_t time){
  clockTime = ((system_time_t)time.hour*MS_IN_HOUR) + ((system_time_t)(time.minute)*MS_IN_MINUTE) + ((system_time_t)(time.second)*MS_IN_SECOND) +(system_time_t)(time.milli);
}