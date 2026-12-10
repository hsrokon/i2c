#include "i2c.h"


void i2c_init(void){
	RCC->APB1ENR |= (1<<21); //i2c clock enabled
	RCC->APB2ENR |= (1<<3); // Port B enabled

	//According to I2C Master mode required sequence (26.3.3)
	I2C1->CR2 |= (8<<0); //Configuring peripheral clock freq (FREQ) 8MHz | Tpclk = 125 ns
	I2C1->CCR |= (1<<15)|(0x07<<0); // Config. Clock Control reg for Fast mode, DUTY=0 | FM 400kHz, Tscl=2500ns, Tpclk=125ns | 2500/(2+1)*125 =apprx 7 = CCR
	//DUTY 0 was chosen, since fPCLK must be multiple of 10MHz to reach 400kHz in FM mode, so DUTY 1 was avoided as our fPCLK is 8MHz
	// CCR=7, (1*7*125)+(2*7*125)=2625ns, 1/2625ns =380.9kHz SCL | if DUTY 1 was chosen, for 8MHz PCLK we would get 320kHz SCL, which is far from desired 400kHz SCL
	I2C1->TRISE |= (3<<0); // 300 ns / 125 ns = 2.4 | Taking intg part, 2 and add 1 = 3 | Max SCL rise time allow for FM is 300 ns
}
