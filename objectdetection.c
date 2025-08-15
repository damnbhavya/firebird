#define F_CPU 14745600
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <math.h>
#include "lcd.h"

void port_init();
void timer5_init();
void velocity(unsigned char, unsigned char);
void motors_delay();

unsigned char ADC_Conversion(unsigned char);
unsigned char ADC_Value;
unsigned char flag1 = 0;
unsigned char flag2 = 0;
unsigned char Left_white_line = 0;
unsigned char Center_white_line = 0;
unsigned char Right_white_line = 0;
unsigned char Front_Sharp_Sensor = 0;
unsigned char Front_IR_Sensor = 0;

void adc_pin_config(void)
{
	DDRF = 0x00;
	PORTF = 0x00;
	DDRK = 0x00;
	PORTK = 0x00;
}

void motion_pin_config(void)
{
	DDRA = DDRA | 0x0F;
	PORTA = PORTA & 0xF0;
	DDRL = DDRL | 0x18;
	PORTL = PORTL | 0x18;
}

void buzzer_pin_config(void)
{
	DDRC = DDRC | 0x08;
	PORTC = PORTC & 0xF7;
}

void port_init()
{
	lcd_port_config();
	adc_pin_config();
	motion_pin_config();
	buzzer_pin_config();
}

void timer5_init()
{
	TCCR5B = 0x00;
	TCNT5H = 0xFF;
	TCNT5L = 0x01;
	OCR5AH = 0x00;
	OCR5AL = 0xFF;
	OCR5BH = 0x00;
	OCR5BL = 0xFF;
	OCR5CH = 0x00;
	OCR5CL = 0xFF;
	TCCR5A = 0xA9;
	TCCR5B = 0x0B;
}

void buzzer_on(void)
{
	unsigned char port_restore = 0;
	port_restore = PINC;
	port_restore = port_restore | 0x08;
	PORTC = port_restore;
}

void buzzer_off(void)
{
	unsigned char port_restore = 0;
	port_restore = PINC;
	port_restore = port_restore & 0xF7;
	PORTC = port_restore;
}

void adc_init()
{
	ADCSRA = 0x00;
	ADCSRB = 0x00;
	ADMUX = 0x20;
	ACSR = 0x80;
	ADCSRA = 0x86;
}

unsigned char ADC_Conversion(unsigned char Ch)
{
	unsigned char a;
	if (Ch > 7)
	{
		ADCSRB = 0x08;
	}
	Ch = Ch & 0x07;
	ADMUX = 0x20 | Ch;
	ADCSRA = ADCSRA | 0x40;
	while ((ADCSRA & 0x10) == 0)
		;
	a = ADCH;
	ADCSRA = ADCSRA | 0x10;
	ADCSRB = 0x00;
	return a;
}

void print_sensor(char row, char coloumn, unsigned char channel)
{
	ADC_Value = ADC_Conversion(channel);
	lcd_print(row, coloumn, ADC_Value, 3);
}

void velocity(unsigned char left_motor, unsigned char right_motor)
{
	OCR5AL = (unsigned char)left_motor;
	OCR5BL = (unsigned char)right_motor;
}

void motion_set(unsigned char Direction)
{
	unsigned char PortARestore = 0;
	Direction &= 0x0F;
	PortARestore = PORTA;
	PortARestore &= 0xF0;
	PortARestore |= Direction;
	PORTA = PortARestore;
}

void forward(void)
{
	motion_set(0x06);
}

void stop(void)
{
	motion_set(0x00);
}

void backward_left(void)
{
	motion_set(0x01);
}

void backward_right(void)
{
	motion_set(0x08);
}

void init_devices(void)
{
	cli();
	port_init();
	adc_init();
	timer5_init();
	sei();
}

int main()
{
	init_devices();
	lcd_set_4bit();
	lcd_init();

	while (1)
	{
		Left_white_line = ADC_Conversion(3);
		Center_white_line = ADC_Conversion(2);
		Right_white_line = ADC_Conversion(1);
		Front_Sharp_Sensor = ADC_Conversion(11);
		Front_IR_Sensor = ADC_Conversion(6);

		flag1 = 0;
		flag2 = 0;

		print_sensor(1, 1, 3);
		print_sensor(1, 5, 2);
		print_sensor(1, 9, 1);
		print_sensor(2, 4, 11);
		print_sensor(2, 8, 6);

		// if((Front_Sharp_Sensor>0x82) || (Front_IR_Sensor<0xF0)){
		// 	flag2 = 1;
		// 	stop();
		// 	buzzer_on();
		// }
		if ((Center_white_line < 0x14) && (flag2 == 0))
		{
			buzzer_on();
			_delay_ms(500);
			buzzer_off();
			_delay_ms(50000);
			flag1 = 1;
			forward();
			velocity(150, 150);
		}
		if ((Left_white_line > 0x14) && (flag1 == 0) && (flag2 == 0))
		{
			flag1 = 1;
			forward();
			velocity(150, 50);
		}
		if ((Right_white_line > 0x14) && (flag1 == 0) && (flag2 == 0))
		{
			flag1 = 1;
			forward();
			velocity(50, 150);
		}
		if ((Center_white_line > 0x14) && (Left_white_line > 0x14) && (Right_white_line > 0x14) && (flag2 == 0))
		{
			forward();
			velocity(0, 0);
		}
		if ((Center_white_line > 0x14) && (Left_white_line > 0x14) && (Right_white_line > 0x14) && (flag2 == 0))
		{
			backward_left();
			velocity(150, 0);
		}
		else if ((Center_white_line > 0x14) && (Left_white_line > 0x14) && (Right_white_line > 0x14) && (flag2 == 0))
		{
			backward_right();
			velocity(0, 150);
		}
	}
}