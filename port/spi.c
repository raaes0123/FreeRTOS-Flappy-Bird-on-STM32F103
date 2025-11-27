#include <stdint.h>
#include "spi.h"

static void pin_config(){
    RCC_APB2ENR |= 0x01;            // Enable AFIO clock (Needed to use AFIO_MAPR)      
    AFIO_MAPR &= ~(7<<24);          // 010: JTAG-DP Disabled and SW-DP Enabled
    AFIO_MAPR |= 2<<24;             // This frees up PB4 (SCK)
    
    // Enable GPIOB clock
    RCC_APB2ENR |= (1 << 3);            // Bit 3 = GPIOBEN

    // SCK as AF Output
    GPIOB_CRL &= ~(3 << 4*SCK);       // Clear MODE2 (output 10MHz)
    GPIOB_CRL |=  (1 << 4*SCK);
    GPIOB_CRL &= ~(3 << (4*SCK+2));   // CNF2 (10) AF Output Push-pull
    GPIOB_CRL |=  (2 << (4*SCK+2));
    
    // // MISO as AF Input
    // GPIOB_CRL &= ~(3 << 4*MISO);       // Clear MODE2 (input 10MHz)
    // GPIOB_CRL &= ~(3 << (4*MIS0+2));   // CNF2 (01) Floating input
    // GPIOB_CRL |=  (1 << (4*MISO+2));
    
    // SCK_ALIAS as GPIO input
    GPIOB_CRL &= ~(3 << 4*SCK_ALIAS);       // Clear MODE2
    GPIOB_CRL &= ~(3 << (4*SCK_ALIAS+2));   // CNF2 (01) Floating Input
    GPIOA_CRL |= (1 << (4*SCK_ALIAS+2));

    // MOSI as AF Output
    GPIOB_CRL &= ~(3 << 4*MOSI);       // Clear MODE2 (output 10MHz)
    GPIOB_CRL |=  (1 << 4*MOSI);
    GPIOB_CRL &= ~(3 << (4*MOSI+2));   // CNF2 (10) AF Output Push-pull
    GPIOB_CRL |=  (2 << (4*MOSI+2));
}

void spi_init(){
    // Configure Port for SPI
    pin_config();
    // Enable SPI clock (SPI3)
    RCC_APB1ENR |= (1 << 15);            // Bit 15 = SPI3EN
    // 1.Select the BR[2:0] bits to define the serial clock baud rate (see SPI_CR3 register).
    SPI_CR3 &= ~(7<<3);         // BR = fpclk/2
    // 2.Select the CPOL and CPHA bits to define one of the four relationships between the
    // data transfer and the serial clock.
    SPI_CR3 &= ~(3<<0);         // CPOL = 0, CPHA = 0
    // 3.Set the DFF bit to define 8- or 16-bit data frame format
    SPI_CR3 &= ~(1<<11);           // 8 bit frame
    // 4.Configure the LSBFIRST bit in the SPI_CR3 register to define the frame format.
    SPI_CR3 &= ~(1<<7);         // MSB first
    // 5. In NSS software mode, set the SSM and SSI bits in the SPI_CR3 register.
    SPI_CR3 |= 1<<9;            // Software slave management
    SPI_CR3 |= 1<<8;            // Force internal NSS high (pretend the master is always selected)
    // 6.The MSTR and SPE bits must be set
    SPI_CR3 |= 1<<2;            // Master selected
    SPI_CR3 |= 1<<6;            // Peripheral enabled
}

void spi_write(uint8_t data){
    // Wait if transfer buffer is not empty
    while(!(SPI_SR & (1<<1)));            
    SPI_DR = data;
    while(SPI_SR & (1<<7));
}

void spi_write16(uint16_t data){
    // Wait if transfer buffer is not empty
    while(!(SPI_SR & (1<<1)));            
    SPI_DR = (data & 0xFF00)>>8;
    while(!(SPI_SR & (1<<1)));            
    SPI_DR = (data & 0x00FF);
    while(SPI_SR & (1<<7));
}