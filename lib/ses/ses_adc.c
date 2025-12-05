#include <avr/io.h>
#include "ses_adc.h"

#define JOYSTICK_PORT        PORTB
#define JOYSTICK_PIN         PINB
#define JOYSTICK_DDR         DDRB
#define JOYSTICK_BIT         5

#define TEMP_SENSOR_PORT     PORTF
#define TEMP_SENSOR_PIN      PINF
#define TEMP_SENSOR_DDR      DDRF
#define TEMP_SENSOR_BIT      2

#define LIGHT_SENSOR_PORT    PORTF
#define LIGHT_SENSOR_PIN     PINF
#define LIGHT_SENSOR_DDR     DDRF
#define LIGHT_SENSOR_BIT     4

#define MICROPHONE_PORT      PORTF
#define MICROPHONE_PIN       PINF
#define MICROPHONE_DDR       DDRF
#define MICROPHONE_BIT_0     0
#define MICROPHONE_BIT_1     1

#define ADC_VREF_SRC         0xC0

void adc_init(void){

//inputa configuration
   JOYSTICK_DDR &= ~(1<<JOYSTICK_BIT);
   JOYSTICK_PORT &= ~(1<<JOYSTICK_BIT);

   TEMP_SENSOR_DDR &= ~(1<<TEMP_SENSOR_BIT);
   TEMP_SENSOR_PORT &= ~(1<<TEMP_SENSOR_BIT);

   LIGHT_SENSOR_DDR &= ~(1<<LIGHT_SENSOR_BIT);
   LIGHT_SENSOR_PORT &= ~(1<<LIGHT_SENSOR_BIT);

   MICROPHONE_DDR &= ~(1<<MICROPHONE_BIT_0);
   MICROPHONE_DDR &= ~(1<<MICROPHONE_BIT_1);
   MICROPHONE_PORT &= ~(1<<MICROPHONE_BIT_0);
   MICROPHONE_PORT &= ~(1<<MICROPHONE_BIT_1);

//disable power reduction mode
   PRR0 &= ~1;

// set voltage reference
   ADMUX |= ADC_VREF_SRC;

//set ALAR to right adjusted result
   ADMUX &= ~(1<<ADLAR);

// set prescaler
   ADCSRA |= ADC_PRESCALE;

// disable auto trigger
   ADCSRA &= ~(1<<ADATE);

// enable ADC
  ADCSRA |= (1<<ADEN);
}

uint16_t adc_read(uint8_t adc_channel){
    switch (adc_channel)
    {
    case 0: 
    ADMUX &= ~(1<<MUX0);
    ADMUX &= ~(1<<MUX1);
    ADMUX &= ~(1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;
    case 1: 
    ADMUX |= (1<<MUX0);
    ADMUX &= ~(1<<MUX1);
    ADMUX &= ~(1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;
    case 2: 
    ADMUX &= ~(1<<MUX0);
    ADMUX |= (1<<MUX1);
    ADMUX &= ~(1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;        
    case 3: 
    ADMUX |= (1<<MUX0);
    ADMUX |= (1<<MUX1);
    ADMUX &= ~(1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;
    case 4: 
    ADMUX &= ~(1<<MUX0);
    ADMUX &= ~(1<<MUX1);
    ADMUX |= (1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;
    case 5: 
    ADMUX |= (1<<MUX0);
    ADMUX &= ~(1<<MUX1);
    ADMUX |= (1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;
    case 6: 
    ADMUX &= ~(1<<MUX0);
    ADMUX |= (1<<MUX1);
    ADMUX |= (1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;
    case 7: 
    ADMUX |= (1<<MUX0);
    ADMUX |= (1<<MUX1);
    ADMUX |= (1<<MUX2);
    ADMUX &= ~(1<<MUX3);
    ADMUX &= ~(1<<MUX4);
    ADCSRB &= ~(1<<MUX5);  
        break;               
    default:
    return ADC_INVALID_CHANNEL;
        break;
    }

    ADCSRA |= (1<<ADSC);
    while(ADCSRA & (1<<ADSC));

    return ADCL +  ((uint16_t)ADCH<<8);
}

int16_t adc_getTemperature(void){
    int32_t adc = adc_read(ADC_TEMP_CH);
    return (int16_t)(((adc - ADC_TEMP_RAW_LOW) * (ADC_TEMP_HIGH - ADC_TEMP_LOW))
    / (ADC_TEMP_RAW_HIGH - ADC_TEMP_RAW_LOW)) + ADC_TEMP_LOW;
}