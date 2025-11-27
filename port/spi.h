#pragma once
// AFIO
#define AFIO_MAPR  (*(volatile uint32_t*)0x40010004)

// SPI
#define SPI_CR3            *((volatile uint32_t*)0x40003C00)
#define SPI_SR             *((volatile uint32_t*)0x40003C08)
#define SPI_DR             *((volatile uint32_t*)0x40003C0C)

// RCC
#define RCC_CR          *((volatile unsigned int*)0x40021000)
#define RCC_CFGR        *((volatile unsigned int*)0x40021004)
#define RCC_APB1ENR     *((volatile unsigned int*)0x4002101C)
#define RCC_APB2ENR     *((volatile unsigned int*)0x40021018)

// GPIOA
#define GPIOA_CRL       *((volatile unsigned int*)0x40010800)
#define GPIOA_CRH       *((volatile unsigned int*)0x40010804)
#define GPIOA_IDR       *((volatile unsigned int*)0x40010808)
#define GPIOA_ODR       *((volatile unsigned int*)0x4001080C)
#define GPIOA_BSRR      *((volatile unsigned int*)0x40010810)

// GPIOB
#define GPIOB_CRL       *((volatile unsigned int*)0x40010C00)
#define GPIOB_CRH       *((volatile unsigned int*)0x40010C04)
#define GPIOB_IDR       *((volatile unsigned int*)0x40010C08)
#define GPIOB_ODR       *((volatile unsigned int*)0x40010C0C)
#define GPIOB_BSRR      *((volatile unsigned int*)0x40010C10)

// Port B (SPI3)
#define SCK    3
//#define MISO   4
#define SCK_ALIAS 4
#define MOSI   5

void spi_init();
void spi_write(uint8_t);
void spi_write16(uint16_t);