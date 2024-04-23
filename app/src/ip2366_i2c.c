
#include "main.h"
#include "my_semihosting.h"


#include "sw_i2c/sw_i2c.h"

#include "stm32l0xx_hal.h"

#define SW_I2C1_SCL_PORT    GPIOB
#define SW_I2C1_SDA_PORT    GPIOB
#define SW_I2C1_SCL_PIN     SCL_2366_Pin
#define SW_I2C1_SDA_PIN     SDA_2366_Pin


//引脚置位
static void GPIO_SetBits(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_SET);
}

//引脚复位
static void GPIO_ResetBits(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
}

//读引脚状态
static uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	return (uint8_t)HAL_GPIO_ReadPin(GPIOx, GPIO_Pin);
}

//SDA引脚切换输入模式
static void sda_in_mode(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
    HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
}

//SDA引脚切换输出模式
static void sda_out_mode(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
    HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
}

//SCL引脚切换输入模式
static void scl_in_mode(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
    HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
}

//SCL引脚切换输出模式
static void scl_out_mode(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
    HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
}

static int sw_i2c_port_initial(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    // i2c_sw SCL
    GPIO_InitStruct.Pin = SW_I2C1_SCL_PIN;
    HAL_GPIO_Init(SW_I2C1_SCL_PORT, &GPIO_InitStruct);
    // i2c_sw SDA
    GPIO_InitStruct.Pin = SW_I2C1_SDA_PIN;
    HAL_GPIO_Init(SW_I2C1_SDA_PORT, &GPIO_InitStruct);
    return 0;
}

static void delay_us(uint32_t us)
{
    // HAL库SysTick的时钟源默认是Cortex System timer，默认与HCLK一致，请注意
    // 并且HAL库SysTick重装载值是Cortex System timer频率除以1000，那是为了方便毫秒延时
    // SysTick重装载值刚好是1毫秒，所以最大延时微秒数就是1000us
    if (us >= 1000) // 超过1000us就先进行毫秒级延时再进行微秒延时
    {
        HAL_Delay(us / 1000);
        us %= 1000;
    }

    uint32_t us_ticks = HAL_RCC_GetHCLKFreq() / 1000000; // 1us所需计数值
    uint32_t delay_ticks = us * us_ticks;                // 延时所需计数值
    int last = SysTick->VAL;                             // 初始计数值
    int curr = last - delay_ticks;                       // 结束计数值
    int val = 0;                                         // 当前计数值

    if (curr >= 0) // 如果结束值大于0则正常计数到结束即可
    {
        do
        {
            val = SysTick->VAL;
        } while ((val < last) && (val >= curr));
    }
    else // 如果结束值小于0，说明当前计数值需要递减到0后，从重装载值再继续递减结束值
    {
        curr += SysTick->LOAD;
        do
        {
            val = SysTick->VAL;
        } while ((val <= last) || (val > curr));
    }
}

static int sw_i2c_port_io_ctl(hal_io_opt_e opt, void *param)
{
    int ret = -1;
    switch (opt)
    {
    case HAL_IO_OPT_SET_SDA_HIGH:
        GPIO_SetBits(SW_I2C1_SDA_PORT, SW_I2C1_SDA_PIN);
        break;
    case HAL_IO_OPT_SET_SDA_LOW:
        GPIO_ResetBits(SW_I2C1_SDA_PORT, SW_I2C1_SDA_PIN);
        break;
    case HAL_IO_OPT_GET_SDA_LEVEL:
        ret = GPIO_ReadInputDataBit(SW_I2C1_SDA_PORT, SW_I2C1_SDA_PIN);
        break;
    case HAL_IO_OPT_SET_SDA_INPUT:
        sda_in_mode();
        break;
    case HAL_IO_OPT_SET_SDA_OUTPUT:
        sda_out_mode();
        break;
    case HAL_IO_OPT_SET_SCL_HIGH:
        GPIO_SetBits(SW_I2C1_SCL_PORT, SW_I2C1_SCL_PIN);
        break;
    case HAL_IO_OPT_SET_SCL_LOW:
        GPIO_ResetBits(SW_I2C1_SCL_PORT, SW_I2C1_SCL_PIN);
        break;
    case HAL_IO_OPT_GET_SCL_LEVEL:
        ret = GPIO_ReadInputDataBit(SW_I2C1_SCL_PORT, SW_I2C1_SCL_PIN);
        break;
    case HAL_IO_OPT_SET_SCL_INPUT:
        scl_in_mode();
        break;
    case HAL_IO_OPT_SET_SCL_OUTPUT:
        scl_out_mode();
        break;
    default:
        break;
    }
    return ret;
}



static sw_i2c_t ip2366_i2c = {
    .hal_init = sw_i2c_port_initial,
    .hal_io_ctl = sw_i2c_port_io_ctl,
    .hal_delay_us = delay_us,
    };



void ip2366_i2c_init(void){
    SW_I2C_initial(&ip2366_i2c);
}


#define IP2366_ADDR 0xEA

uint16_t ip2366_read_sys_voltage(void){
    HAL_Delay(1);
    uint8_t low=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x52,&low,1)!=1){
        //读取错误
        return 0;
    }
    HAL_Delay(1);
    uint8_t high=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x53,&high,1)!=1){
        //读取错误
        return 0;
    }
    return (high<<8)|low;
}

uint16_t ip2366_read_sys_current(void){
    HAL_Delay(1);
    uint8_t low=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x70,&low,1)!=1){
        //读取错误
        return 0;
    }
    HAL_Delay(1);
    uint8_t high=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x71,&high,1)!=1){
        //读取错误
        return 0;
    }
    return (high<<8)|low;
}

uint16_t ip2366_read_sys_power(void){
    HAL_Delay(1);
    uint8_t low=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x74,&low,1)!=1){
        //读取错误
        return 0;
    }
    HAL_Delay(1);
    uint8_t high=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x75,&high,1)!=1){
        //读取错误
        return 0;
    }
    return (high<<8)|low;
}

uint8_t ip2366_read_typec_state(void){
    HAL_Delay(1);
    uint8_t state=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x34,&state,1)!=1){
        //读取错误
        return 0;
    }
    return state;
}

uint8_t ip2366_read_state0(void){
    HAL_Delay(1);
    uint8_t state=0;
    if(SW_I2C_Read_8addr(&ip2366_i2c,IP2366_ADDR,0x31,&state,1)!=1){
        //读取错误
        return 0;
    }
    return state;
}
