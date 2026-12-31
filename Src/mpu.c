#include "mpu.h"

void mpu_write_reg(uint8_t reg, uint8_t val){
	uint8_t payload[2]={reg, val};// the register address and what is to be written on that register is loaded in payload array
	i2c_write_bytes(placeholder_will_be_replaced, payload, 2);
}

void mpu_init(void){

}


