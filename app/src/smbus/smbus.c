
/**
 *
 * 模拟i2c以及smbus源码,保留原作者协议
 *
 */
#include "smbus.h"

#define READ_SDA HAL_GPIO_ReadPin(ctx->port, ctx->sda_pin)
#define SCL_H HAL_GPIO_WritePin(ctx->port, ctx->scl_pin, GPIO_PIN_SET)
#define SCL_L HAL_GPIO_WritePin(ctx->port, ctx->scl_pin, GPIO_PIN_RESET)
#define SDA_H HAL_GPIO_WritePin(ctx->port, ctx->sda_pin, GPIO_PIN_SET)
#define SDA_L HAL_GPIO_WritePin(ctx->port, ctx->sda_pin, GPIO_PIN_RESET)

void smbus_init(smbus_ctx *ctx, GPIO_TypeDef *port, uint16_t scl_pin, uint16_t sda_pin) {
  ctx->port = port;
  ctx->scl_pin = scl_pin;
  ctx->sda_pin = sda_pin;
}

// 模拟I2C部分开始---------------------------------------------------------------------------------------
//  IO端口方向设置为输出
static void SDA_OUT(const smbus_ctx *ctx) {
  GPIO_InitTypeDef GPIO_InitStruct;
  GPIO_InitStruct.Pin = ctx->sda_pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(ctx->port, &GPIO_InitStruct);
}
// IO端口方向设置为输入
static void SDA_IN(const smbus_ctx *ctx) {
  GPIO_InitTypeDef GPIO_InitStruct;
  GPIO_InitStruct.Pin = ctx->sda_pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(ctx->port, &GPIO_InitStruct);
}

static void delay_us(uint32_t us) {
  // HAL库SysTick的时钟源默认是Cortex System timer，默认与HCLK一致，请注意
  // 并且HAL库SysTick重装载值是Cortex System
  // timer频率除以1000，那是为了方便毫秒延时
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
    do {
      val = SysTick->VAL;
    } while ((val < last) && (val >= curr));
  } else // 如果结束值小于0，说明当前计数值需要递减到0后，从重装载值再继续递减结束值
  {
    curr += SysTick->LOAD;
    do {
      val = SysTick->VAL;
    } while ((val <= last) || (val > curr));
  }
}
// 产生IIC起始信号
static void smbus_start(const smbus_ctx *ctx) {
  delay_us(50);
  SDA_OUT(ctx);
  SCL_H;
  SDA_H;
  delay_us(10);
  SDA_L;
  delay_us(10);
  SCL_L;
  delay_us(5);
}
// 产生IIC停止信号
static void smbus_stop(const smbus_ctx *ctx) {
  delay_us(50);
  SDA_OUT(ctx);
  SCL_H;
  SDA_L;
  delay_us(10);
  SDA_H;
  delay_us(10);
}
// 产生ACK应答
static void smbus_ack(const smbus_ctx *ctx) {
  SDA_OUT(ctx);
  SCL_L;
  SDA_L;
  delay_us(10);
  SCL_H;
  delay_us(10);
  SCL_L;
  delay_us(5);
}
// 不产生ACK应答
static void smbus_nack(const smbus_ctx *ctx) {
  SDA_OUT(ctx);
  SCL_L;
  SDA_H;
  delay_us(10);
  SCL_H;
  delay_us(10);
  SCL_L;
  delay_us(5);
}
// 等待应答信号到来，返回值：1表示Ack，0表示NAck
static uint8_t smbus_wait_ack(const smbus_ctx *ctx) {
  uint16_t timeout = 1000;
  SDA_OUT(ctx);
  SCL_L;
  SDA_H;
  SDA_IN(ctx); // SDA设置为输入
  delay_us(50);
  while (READ_SDA) {
    timeout--;
    if (timeout == 0) {
      smbus_stop(ctx);
      return 1;
    }
    delay_us(1);
  }
  SCL_H; // 在从机应答期间，给予一个SCL高电平信号
  delay_us(10);
  SCL_L;
  delay_us(10);
  return 0;
}
// 往总线写一个字节内容
static void smbus_write(const smbus_ctx *ctx, uint8_t dat) {
  SDA_OUT(ctx);
  for (uint8_t i = 0; i < 8; i++) {
    if ((dat & 0x80) >> 7)
      SDA_H;
    else
      SDA_L;
    dat <<= 1;
    delay_us(10);
    SCL_H; // 置时钟线为高，通知被控器开始接收数据位
    delay_us(10);
    SCL_L;
    delay_us(10);
  }
  delay_us(5);
}
// 读1个字节，ack=1时，发送ACK，ack=0，发送nACK
static uint8_t smbus_read(const smbus_ctx *ctx) {
  uint8_t receive = 0;
  SDA_IN(ctx); // SDA设置为输入
  SCL_L;
  delay_us(300); // 读取前要加足够长的延时，不然容易出错！
  for (uint8_t i = 0; i < 8; i++) {
    delay_us(20);
    SCL_H;
    receive <<= 1;
    if (READ_SDA)
      receive++;
    delay_us(10);
    SCL_L;
  }
  delay_us(5);
  return receive;
}
// 模拟I2C部分结束---------------------------------------------------------------------------------------

// smbus
//  CRC校验函数
static uint8_t calculate_crc8(uint8_t *message,
                              uint8_t len) // CRC-8校验 X8+X2+X+1
{
  uint8_t crc = 0;
  while (len--) {
    crc ^= (*message++);
    for (uint8_t i = 0; i < 8; i++) {
      if (crc & 0x80)
        crc = (crc << 1) ^ 0x07;
      else
        crc <<= 1;
    }
  }
  return crc;
}

// SMBus写区块指令，返回0表示正常
// slave_addr表示从机地址，放高7位，最后1位无效
// cmd表示写入的寄存器地址
// dat表示要写入的数据的指针
// dat_len表示写入数据的长度
smbus_status smbus_write_block(const smbus_ctx *ctx, uint8_t slave_addr,
                               uint8_t cmd, uint8_t *dat, uint8_t dat_len) {
  if (dat_len > 64)
    return 0;
  slave_addr &= 0xFE; // 只保留前7位地址
  smbus_start(ctx);
  smbus_write(ctx, slave_addr);
  if (smbus_wait_ack(ctx))
    return 1;

  smbus_write(ctx, cmd);
  if (smbus_wait_ack(ctx))
    return 2;

  smbus_write(ctx, dat_len);
  if (smbus_wait_ack(ctx))
    return 3;

  // 第4位开始为block数据
  for (uint8_t i = 0; i < dat_len; i++) {
    smbus_write(ctx, dat[i]);
    if (smbus_wait_ack(ctx))
      return 4;
  }

  smbus_stop(ctx);
  return 0;
}

// SMBus读区块指令，返回实际block数据长度，返回0表示正常
// slave_addr表示从机地址，放高7位，最后1位无效
// cmd表示读取的寄存器地址
// dat表示返回的数据要保存到的变量的指针
// dat_len表示读取长度(最多64字节)
smbus_status smbus_read_block(const smbus_ctx *ctx, uint8_t slave_addr,
                              uint8_t cmd, uint8_t *dat, uint8_t dat_len) {
  if (dat_len > 64)
    return 0;
  slave_addr &= 0xFE; // 只保留前7位地址
  // 保存传输期间所有数据，其格式如下:
  // 从机写地址+命令+从机读地址+后续数据长度+写block时写入的地址(2字节)+数据(最多64字节)
  uint8_t message[70] = {0};
  uint8_t pec = 0; // 校验字节
  message[0] = slave_addr;
  message[1] = cmd;
  message[2] = slave_addr + 1;
  smbus_start(ctx);
  smbus_write(ctx, slave_addr);
  if (smbus_wait_ack(ctx))
    return 1;

  smbus_write(ctx, cmd);
  if (smbus_wait_ack(ctx))
    return 2;

  smbus_start(ctx);
  smbus_write(ctx, slave_addr + 1);
  if (smbus_wait_ack(ctx))
    return 3;

  // 读取到的第1个字节为之后接收的数据长度
  message[3] = smbus_read(ctx);
  if (message[3] != dat_len + 2)
    return 4;
  smbus_ack(ctx);

  message[4] = smbus_read(ctx); // 写block时候发送的寄存器低位地址
  smbus_ack(ctx);
  message[5] = smbus_read(ctx); // 写block时候发送的寄存器高位地址
  smbus_ack(ctx);

  // 从block中读取数据，最长64个字节
  for (uint8_t i = 0; i < dat_len && i < 64; i++) {
    message[i + 6] = smbus_read(ctx);
    smbus_ack(ctx);
  }
  pec = smbus_read(ctx);
  smbus_nack(ctx);
  smbus_stop(ctx);

  if (pec != calculate_crc8(message, dat_len + 6))
    return 5;

  for (uint8_t i = 0; i < dat_len && i < 64; i++)
    dat[i] = message[i + 6];

  return 0;
}

// SMBus读一个字，返回0表示正常
// slave_addr表示从机地址，放前7位，最后1位无效
// cmd表示读取的寄存器地址
// dat表示返回的数据要保存到的变量的指针
smbus_status smbus_read_u16(const smbus_ctx *ctx, uint8_t slave_addr,
                            uint8_t cmd, uint16_t *dat) {
  slave_addr &= 0xFE; // 只保留前7位地址
  // 保存传输期间所有数据，其格式如下:
  // 从机写地址+命令+从机读地址+数据(2字节)
  uint8_t message[5] = {0};
  uint8_t pec = 0;
  message[0] = slave_addr;
  message[1] = cmd;
  message[2] = slave_addr + 1;
  smbus_start(ctx);
  smbus_write(ctx, slave_addr);
  if (smbus_wait_ack(ctx)){
    return 1;
  }

  smbus_write(ctx, cmd);
  if (smbus_wait_ack(ctx))
    return 2;

  smbus_start(ctx);
  smbus_write(ctx, slave_addr + 1);
  if (smbus_wait_ack(ctx))
    return 3;

  message[3] = smbus_read(ctx);
  smbus_ack(ctx);
  message[4] = smbus_read(ctx);
  smbus_ack(ctx);
  pec = smbus_read(ctx); // 数据校验
  smbus_nack(ctx);
  smbus_stop(ctx);

  // 对传输数据进行crc校验
  if (pec != calculate_crc8(message, 5))
    return 4;

  *dat = (message[4] << 8) | message[3];

  return 0;
}
