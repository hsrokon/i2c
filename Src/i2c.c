#include "i2c.h"


void i2c_init(void){
	RCC->APB1ENR |= (1<<21); //i2c clock enabled
	RCC->APB2ENR |= (1<<3); // Port B enabled for PB6/7(SCL,SDA)

	GPIOB->CRL &= ~(0xFF<<24);
	GPIOB->CRL |= (0xFF<<24);
	// SCL,SDA configured for AFO Open-Drain 50MHz.
	// Open-Drain lets multiple device use SCL,SDA by pulling low or releasing to high without shorting 3.3v to GND, because of 4.7k Ohm register in between

	/* Master Slave communication on Open-Drain working principle
	 * Master wants SDA LOW (0): Master puts voltage on its own NMOS gate -> its NMOS turns ON -> current flows from 3.3V through pull-up resistor into its NMOS to GND -> SDA is 0V (LOW).
	 * Master finishes & wants to let go: Master removes voltage from its NMOS gate -> its NMOS turns OFF -> 3.3V through the pull-up resistor charges the SDA wire back up to 3.3V (HIGH) over a short "rise time".
	 * Slave wants to send ACK (0): Slave puts voltage on its own NMOS gate -> its NMOS turns ON -> current flows from 3.3V through the same pull-up resistor into the slave's NMOS to GND -> SDA drops back to 0V (LOW).
	 * Slave finishes ACK: Slave removes voltage from its NMOS gate -> its NMOS turns OFF -> nothing pulls SDA to GND anymore -> pull-up resistor brings SDA back up to 3.3V (HIGH).
	 * */

	//Resetting i2c before configuring
	I2C1->CR1 |= (1<<15); // Peripheral under reset state
	I2C1->CR1 &= ~(1<<15); // Peripheral not under reset state

	//According to I2C Master mode required sequence (26.3.3 - rm008)
	I2C1->CR2 &= ~(0x3F);
	I2C1->CR2 |= (8<<0); //Configuring peripheral clock freq (FREQ) 8MHz | Tpclk = 125 ns
	I2C1->CCR &= ~((1<<15)|(0xFFF<<0));
	I2C1->CCR |= (1<<15)|(0x07<<0);//CCR controls serial clock in master mode | 0x07 = 7
	// Config. Clock Control reg for Fast mode, DUTY=0(Tlow/Thigh=2/1) | Fast Mode: Target values 400kHz,Tscl=2500ns, & we have Tpclk=125ns | 2500/(2+1)*125 = 6.67 = ~ 7 = CCR
	// Tlow = fall time+SCL low pulse width = 2*7*125= 1750ns | Thigh = rise time+SCL high pulse width = 1*7*125 = 875ns | Tlow+Thigh=2625ns(381kHz), for CCR=6, Tlow+Thigh=2250ns(444kHz, higher than 400kHz)
	// DUTY 0 was chosen, since for DUTY 1 fPCLK must need to be multiple of 10MHz to reach 400kHz in FM mode, so it was avoided as our fPCLK is 8MHz
	// if DUTY 1 was chosen, for 8MHz PCLK, after calculating we would get 320kHz SCL, which is far from desired 400kHz SCL
	I2C1->TRISE |= (3<<0); // 300 ns / 125 ns = 2.4 | Taking intg part, 2 and add 1 = 3 | Max SCL rise time allow for FM is 300 ns

	I2C1->CR1 |= (1<<0); // I2C ENABLED
}

void clear_address(void){
	volatile uint32_t temp;
	temp = (I2C1->SR1); //reading SR1
	temp = (I2C1->SR2); //reads SR2 and clears the flag
	(void)temp;//avoiding unused variable warning
}

//I2C Write flow:
// Start condition > Device Addr + Write > ACK > Reg Addr.> ACK > Data> ACK > Stop condition
void i2c_write_bytes(uint8_t target_addr, const uint8_t *data, uint16_t len){ //len tell total number of bytes we are sending
	if (len == 0) return; // Precaution, if mistakenly called with len 0 so it does not generate a start condition & wait for BTF(Byte Transferred) while no data written to DR

	I2C1->CR1 |= (1<<8);// Start Generation set
	while(!(I2C1->SR1 & (1<<0))); // Wait till start condition generated

	I2C1->DR = (uint8_t)((target_addr<<1) | 0); // 7:1 = Target address, 0 = Write req
	//Checking ADDR = will be set if slave replied ACK
	while(!(I2C1->SR1 & (1<<1))); // Wait till ADDR flag is set, if so than it means ACK is done and Address transfer complete
	clear_address(); //ADDR flag cleared

	//Sending bytes | after sending the slave address, now here we send the register and values that will be written consequently, here "data" parameter includes the register and value, and "len" is the length of the array
	for(uint16_t i=0; i<len; i++){
		while(!(I2C1->SR1 & (1<<7))); //Check & Wait for TxE flag
		I2C1->DR = data[i]; //Sending bytes 1 by 1
	}

	while(!(I2C1->SR1 & (1<<2))); // Waiting for BTF (Byte Transferred) to set = 1.
	I2C1->CR1 |= (1<<9); // Stop Generation, also clears BTF
}

//I2C Read reg flow:
// Start condition > Device Addr + Write > ACK > Reg Addr.> ACK > Repeated Start > Device Addr + Read > ACK > "MasterReceive/SlaveTransmit" > NACK > Stop condition
// In "MasterReceive/SlaveTransmit", for 1 byte read it's only Data[0], for n byte read its (Data[0..N-2]>ACK)*(N-1) Data(N-1)
void i2c_read_reg(uint8_t target_addr, uint8_t reg_address, const uint8_t *data, uint16_t len){
	if(len==0) return;

	I2C1->CR1 |= (1<<8); //Start generation
	while(!(I2C1->SR1 & (1<<0)));//Waiting for start condition generated

	I2C1->DR = (uint8_t)(target_addr<<1 | 0);//Transferring device address
	while(!(I2C1->SR1 & (1<<1))); //Waiting for ADDR to set
	clear_address();

	I2C1->DR = reg_address; //Declaring the register I want to read
	while(!(I2C1->SR1 & (1<<2))); //Waiting for Byte Transferred to set 1

}
