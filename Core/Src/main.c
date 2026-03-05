/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Esercizio LCD - Scansione caratteri ASCII con Driver LL
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdio.h>

/* USER CODE BEGIN Includes */
// Header necessari per far funzionare le macro LL_GPIO
#include "stm32c0xx_ll_gpio.h"
#include "stm32c0xx_ll_bus.h"
/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// Macro per semplificare l'uso delle librerie LL basate sui pin della foto
#define SET(c)      LL_GPIO_SetOutputPin(c##_GPIO_Port, c##_Pin)
#define RESET(c)    LL_GPIO_ResetOutputPin(c##_GPIO_Port, c##_Pin)
#define DIR_IN(c)   LL_GPIO_SetPinMode(c##_GPIO_Port, c##_Pin, LL_GPIO_MODE_INPUT)
#define DIR_OUT(c)  LL_GPIO_SetPinMode(c##_GPIO_Port, c##_Pin, LL_GPIO_MODE_OUTPUT)
#define READ(c)     LL_GPIO_IsInputPinSet(c##_GPIO_Port, c##_Pin)
/* USER CODE END PD */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);

/* USER CODE BEGIN PFP */
void Delay_uS(int uSTim);
void setLcdDataPort(uint8_t portDato);
int lcdCheckBusy(void);
void lcdInit(void);
void lcdSendChar(char c);
void lcdSendCmd(uint8_t cmd);
void lcdTextWrite(uint8_t row, uint8_t col, char *str, uint8_t clear, uint8_t delay);
/* USER CODE END PFP */

/* USER CODE BEGIN 0 */
void Delay_uS(int uSTim) {
    for(int i = 0; i < (uSTim * 8); i++) { __NOP(); }
}

void setLcdDataPort(uint8_t portDato) {
    if (portDato & 0x01) SET(db4); else RESET(db4);
    if (portDato & 0x02) SET(db5); else RESET(db5);
    if (portDato & 0x04) SET(db6); else RESET(db6);
    if (portDato & 0x08) SET(db7); else RESET(db7);
}

int lcdCheckBusy(void) {
    int busy = 0;
    DIR_IN(db7);
    SET(rw);
    RESET(rs);
    Delay_uS(2);
    SET(en);
    Delay_uS(2);
    busy = READ(db7);
    RESET(en);
    // Secondo impulso (necessario per protocollo 4-bit)
    Delay_uS(2);
    SET(en);
    Delay_uS(2);
    RESET(en);
    DIR_OUT(db7);
    return busy;
}

void lcdInit(void) {
    RESET(en); RESET(rs); RESET(rw);
    HAL_Delay(150);
    // Sequenza inizializzazione 4 bit
    setLcdDataPort(0x03);
    SET(en); Delay_uS(5); RESET(en);
    HAL_Delay(5);
    SET(en); Delay_uS(5); RESET(en);
    HAL_Delay(1);
    SET(en); Delay_uS(5); RESET(en);
    setLcdDataPort(0x02);
    SET(en); Delay_uS(5); RESET(en);

    lcdSendCmd(0x28); // 2 righe, 5x8
    lcdSendCmd(0x0C); // Display ON
    lcdSendCmd(0x06); // Incremento automatico
    lcdSendCmd(0x01); // Clear
    HAL_Delay(2);
}

void lcdSendCmd(uint8_t cmd) {
    while(lcdCheckBusy());
    RESET(rs); RESET(rw);
    setLcdDataPort((cmd >> 4) & 0x0F);
    SET(en); Delay_uS(5); RESET(en);
    setLcdDataPort(cmd & 0x0F);
    SET(en); Delay_uS(5); RESET(en);
}

void lcdSendChar(char c) {
    while(lcdCheckBusy());
    SET(rs); RESET(rw);
    setLcdDataPort((c >> 4) & 0x0F);
    SET(en); Delay_uS(5); RESET(en);
    setLcdDataPort(c & 0x0F);
    SET(en); Delay_uS(5); RESET(en);
}

void lcdTextWrite(uint8_t row, uint8_t col, char *str, uint8_t clear, uint8_t delay) {
    if(clear) lcdSendCmd(0x01);
    uint8_t addr = (row == 0) ? (0x80 + col) : (0xC0 + col);
    lcdSendCmd(addr);
    while(*str) {
        lcdSendChar(*str++);
        if(delay) HAL_Delay(delay);
    }
}
/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  /* USER CODE BEGIN 2 */
  lcdInit();
  uint8_t i = 0;
  char buff[16];
  /* USER CODE END 2 */

  while (1)
  {
    /* USER CODE BEGIN 3 */
    lcdSendCmd(0x01);

    sprintf(buff, "Char %4d -> ", i);
    lcdTextWrite(0, 0, buff, 0, 0);
    lcdSendChar(i);

    sprintf(buff, "Char 0x%02X -> %c", i, (i < 32) ? ' ' : i);
    lcdTextWrite(1, 0, buff, 0, 0);

    i += 1;
    HAL_Delay(750);
    /* USER CODE END 3 */
  }
}

/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  __HAL_FLASH_SET_LATENCY(FLASH_LATENCY_1);
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) { Error_Handler(); }
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSE;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK) { Error_Handler(); }
}

/**
  * @brief GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);

  /* Reset Output Pins */
  LL_GPIO_ResetOutputPin(db4_GPIO_Port, db4_Pin);
  LL_GPIO_ResetOutputPin(db5_GPIO_Port, db5_Pin);
  LL_GPIO_ResetOutputPin(db6_GPIO_Port, db6_Pin);
  LL_GPIO_ResetOutputPin(db7_GPIO_Port, db7_Pin);
  LL_GPIO_ResetOutputPin(rs_GPIO_Port, rs_Pin);
  LL_GPIO_ResetOutputPin(rw_GPIO_Port, rw_Pin);
  LL_GPIO_ResetOutputPin(en_GPIO_Port, en_Pin);

  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;

  /* Initialize Pins */
  GPIO_InitStruct.Pin = db4_Pin; LL_GPIO_Init(db4_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = db5_Pin; LL_GPIO_Init(db5_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = db6_Pin; LL_GPIO_Init(db6_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = db7_Pin; LL_GPIO_Init(db7_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = rs_Pin;  LL_GPIO_Init(rs_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = rw_Pin;  LL_GPIO_Init(rw_GPIO_Port, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = en_Pin;  LL_GPIO_Init(en_GPIO_Port, &GPIO_InitStruct);
}

void Error_Handler(void) { __disable_irq(); while (1) {} }
