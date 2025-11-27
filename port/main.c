/*
FreeRTOS Based Flappy Bird on STM32F103RCT
*/

/* FreeRTOS includes. */
#include <stddef.h>
#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include <timers.h>
#include <semphr.h>
#include "main.h"
#include "lcd.h"
#include "spi.h"



// Double buffer for monochrome display
uint8_t buf_A[HEIGHT][WIDTH/8];
uint8_t buf_B[HEIGHT][WIDTH/8];

uint8_t (*front_buffer)[WIDTH/8] = buf_A;           // Pointer to an array of n-integers
uint8_t (*back_buffer)[WIDTH/8] = buf_B;

// 5x7 font for uppercase letters, digits, and space
const uint8_t font5x7[][5] = {
    // ' ' (space)
    {0x00,0x00,0x00,0x00,0x00},
    // 'A'
    {0x7C,0x12,0x11,0x12,0x7C},
    // 'B'
    {0x7F,0x49,0x49,0x49,0x36},
    // 'C'
    {0x3E,0x41,0x41,0x41,0x22},
    // 'D'
    {0x7F,0x41,0x41,0x22,0x1C},
    // 'E'
    {0x7F,0x49,0x49,0x49,0x41},
    // 'F'
    {0x7F,0x09,0x09,0x09,0x01},
    // 'G'
    {0x3E,0x41,0x49,0x49,0x7A},
    // 'H'
    {0x7F,0x08,0x08,0x08,0x7F},
    // 'I'
    {0x00,0x41,0x7F,0x41,0x00},
    // 'J'
    {0x20,0x40,0x41,0x3F,0x01},
    // 'K'
    {0x7F,0x08,0x14,0x22,0x41},
    // 'L'
    {0x7F,0x40,0x40,0x40,0x40},
    // 'M'
    {0x7F,0x02,0x0C,0x02,0x7F},
    // 'N'
    {0x7F,0x04,0x08,0x10,0x7F},
    // 'O'
    {0x3E,0x41,0x41,0x41,0x3E},
    // 'P'
    {0x7F,0x09,0x09,0x09,0x06},
    // 'Q'
    {0x3E,0x41,0x51,0x21,0x5E},
    // 'R'
    {0x7F,0x09,0x19,0x29,0x46},
    // 'S'
    {0x46,0x49,0x49,0x49,0x31},
    // 'T'
    {0x01,0x01,0x7F,0x01,0x01},
    // 'U'
    {0x3F,0x40,0x40,0x40,0x3F},
    // 'V'
    {0x1F,0x20,0x40,0x20,0x1F},
    // 'W'
    {0x3F,0x40,0x38,0x40,0x3F},
    // 'X'
    {0x63,0x14,0x08,0x14,0x63},
    // 'Y'
    {0x07,0x08,0x70,0x08,0x07},
    // 'Z'
    {0x61,0x51,0x49,0x45,0x43},
    // '0'
    {0x3E,0x45,0x49,0x51,0x3E},
    // '1'
    {0x00,0x21,0x7F,0x01,0x00},
    // '2'
    {0x21,0x43,0x45,0x49,0x31},
    // '3'
    {0x42,0x41,0x51,0x69,0x46},
    // '4'
    {0x0C,0x14,0x24,0x7F,0x04},
    // '5'
    {0x72,0x51,0x51,0x51,0x4E},
    // '6'
    {0x1E,0x29,0x49,0x49,0x06},
    // '7'
    {0x40,0x47,0x48,0x50,0x60},
    // '8'
    {0x36,0x49,0x49,0x49,0x36},
    // '9'
    {0x30,0x49,0x49,0x4A,0x3C}
};


enum GameState {MAINMENU,PLAYING,GAMEOVER};
enum GameState state = MAINMENU;

uint16_t score;

struct Pipe{
    int16_t uc_pipe_pos_x;             // Initial pipe position (x-pos)
    int16_t uc_pipe_gap_pos_y;         // Where is the fixed-width pipe-gap (y-pos)
};

int16_t uc_bird_pos;

// Array of pipes
struct Pipe p[NUM_PIPES];

TaskHandle_t xGameTaskH = NULL;        // Task handle for Game task
TaskHandle_t xRenderTaskH = NULL;        // Task handle for Render task

void delay_us(uint32_t us){
    SYST_RVR = 8*us-1;
    SYST_CVR = 0;
    SYST_CSR |= 1 << 0;                 // Enable Systick
    while(!(SYST_CSR & (1<<CNTFLAG)));
    SYST_CSR &= ~(1 << 0);             // Disable Systick
}

void delay_ms(uint32_t ms){
    SYST_RVR = 8000*ms-1;
    SYST_CVR = 0;
    SYST_CSR |= 1 << 0;                 // Enable Systick
    while(!(SYST_CSR & (1<<CNTFLAG)));
    SYST_CSR &= ~(1 << 0);             // Disable Systick
}

void *memset(void *s, int c, size_t n) {
    unsigned char *ptr = s;
    while (n--) {
        *ptr++ = (unsigned char)c;
    }
    return s;
}


void *memcpy(void *d, void *s, size_t n) {
    unsigned char *sptr = s;
    unsigned char *dptr = d;
    while (n--) {
        *dptr++ = *sptr++;
    }
    return d;
}

void fillScreen(uint16_t color) {
    ST7735S_SetAddrWindow(0, 0, 132, 132); // 132x132
    uint16_t pixel_count = 132*132;
    clrPin(CS);
    setPin(DCX); // Data mode

    for (uint16_t i = 0; i < pixel_count; i++) {
        spi_write16(color);
    }
    setPin(CS);
}

// Send the front_buffer frame to the LCD using SPI_write 
void sendFrame() {
    ST7735S_SetAddrWindow(0, 0, HEIGHT, WIDTH); // 132x132
    clrPin(CS);
    setPin(DCX); // Data mode

    for (uint16_t i = 0; i < HEIGHT; i++) {
        for (uint16_t j = 0; j < WIDTH/8; j++) {
            for(uint8_t k = 0 ; k < 8 ; k++){
                uint16_t data = (front_buffer[i][j] & (0x80 >> k)) == 0 ? 0:0xFFFF;
                spi_write16(data);
            }
            // Extra 4 pixels to make the width equal to 132 ie for pixels 128 to 131
            if(j == (WIDTH/8-1)){
                spi_write16(0);
                spi_write16(0);
                spi_write16(0);
                spi_write16(0);
            }
        }
    }
    setPin(CS);
}

void setPixel(uint8_t x, uint8_t y){
    back_buffer[x][y/8] |= (0x80 >> (y%8));
}

void itoa(uint16_t num, char* a) {
    uint8_t i = 0;

    if (num == 0) {
        a[i++] = '0';
    } else {
        while (num > 0) {
            a[i++] = (num % 10) + '0';
            num /= 10;
        }
    }

    // Reverse the string
    for (uint8_t j = 0; j < i / 2; j++) {
        char tmp = a[j];
        a[j] = a[i - j - 1];
        a[i - j - 1] = tmp;
    }
}

// Helper function to draw a character at (x, y)
void drawChar(uint8_t ch, int x, int y) {
    int index = 0;
    if(ch >= 'A' && ch <= 'Z') index = ch - 'A' + 1;
    else if(ch >= '0' && ch <= '9') index = ch - '0' + 27;
    else if(ch == ' ') index = 0;
    else return;

    for(int col=0; col<5; col++) {
        uint8_t line = font5x7[index][col];
        for(int row=0; row<7; row++) {
            if(line & (1 << row)) {
                if(x+col < 128 && y-row < 128)
                    if(ch >= 'A' && ch <='Z')
                        setPixel(x+col,y-row);
                    else
                        setPixel(x+col,y+row-6);
            }
        }
    }
}

// Draw a string
void drawString(const char* str, int x, int y) {
    while(*str) {
        drawChar(*str, x, y);
        x += 6; // 5 pixels + 1 pixel spacing
        str++;
    }
}
uint8_t menu_rendered;
uint8_t gameOverMenu_rendered;

void resetGame(){
    score = 0;
    uc_bird_pos = 80;
    p[0].uc_pipe_pos_x = 50;
    p[0].uc_pipe_gap_pos_y = PIPE_GAP_POS_Y_1;
    p[1].uc_pipe_pos_x = 100;
    p[1].uc_pipe_gap_pos_y = PIPE_GAP_POS_Y_2;
    p[2].uc_pipe_pos_x = 150;
    p[2].uc_pipe_gap_pos_y = PIPE_GAP_POS_Y_3;
    menu_rendered = 0;
    gameOverMenu_rendered = 0;
}

// Main menu
void mainMenu(){
    //fillScreen(0);
    drawString("WELCOME TO", 40, 100);
    drawString("FLAPPY BIRD", 38, 80);
    drawString("PRESS K3 TO START", 20, 60);
    resetGame();
    vTaskDelay(pdMS_TO_TICKS(100));
    if(!(GPIOC_IDR & (1<<SW))){
        vTaskDelay(pdMS_TO_TICKS(10));
        if(!(GPIOC_IDR & (1<<SW))){
            state = PLAYING;
        }
    }
}

// Game Over menu
void gameOverMenu(){
    char score_string[4];// = {'\0','\0','\0','\0'};
    itoa(score>>2,score_string);
    drawString("GAME OVER", 40, 100);
    drawString("SCORE ", 54, 80);
    drawString(score_string, 64, 60);
    drawString("PRESS K3 TO RESTART", 12, 40);
    gameOverMenu_rendered = 0;
    vTaskDelay(pdMS_TO_TICKS(100));
    if(!(GPIOC_IDR & (1<<SW))){
        vTaskDelay(pdMS_TO_TICKS(10));
        if(!(GPIOC_IDR & (1<<SW))){
            resetGame();
            state = PLAYING;
        }
    }
}

// Draw on the back buffer
void drawPipe(struct Pipe *p) {
    for(uint8_t k = 0 ; k < NUM_PIPES ; k++){
        // Lower pipe
        for (uint8_t i = 0; i < PIPE_WIDTH; i++) {
            for(uint8_t j = 0 ; j < p[k].uc_pipe_gap_pos_y ; j++){
                int16_t x = i+p[k].uc_pipe_pos_x; 
                if(x<127 && x>=0)
                    setPixel(x,j);
            }
        }

        // Lower pipe
        for (uint8_t i = 0; i < PIPE_WIDTH; i++) {
            for(uint8_t j = PIPE_GAP+p[k].uc_pipe_gap_pos_y ; j < HEIGHT ; j++){
                int16_t x = i+p[k].uc_pipe_pos_x; 
                if(x<127 && x>=0)
                    setPixel(x,j);
            }
        }
    }
}

// Draw on the back buffer
void drawBird() {
    for (uint8_t i = 0 ; i < BIRD_HEIGHT ; i++){
        for(uint8_t j = 0 ; j < BIRD_WIDTH ; j++){
            setPixel(i+BIRD_X,j+uc_bird_pos);
        }
    }
}

void updateBird(){
    if(!(GPIOC_IDR & (1<<SW))){
        vTaskDelay(pdMS_TO_TICKS(10));
        if(!(GPIOC_IDR & (1<<SW))){
            uc_bird_pos += 2;
        }
        else
            uc_bird_pos -= 2;
    }
    else{
        uc_bird_pos -= 2;
    }
    drawBird();
}

void updatePipe(){
    for(uint8_t i = 0 ; i < NUM_PIPES ; i++){
        p[i].uc_pipe_pos_x--;
        // Reset pos if goes out of screen
        if(p[i].uc_pipe_pos_x+PIPE_WIDTH <= 0){
            p[i].uc_pipe_pos_x = 150;
        }
    }
    drawPipe(p);
}

void detectCollision(){
    for(uint8_t i = 0 ; i < NUM_PIPES ; i++){
        if(BIRD_X+BIRD_WIDTH > p[i].uc_pipe_pos_x && BIRD_X+BIRD_WIDTH < p[i].uc_pipe_pos_x+PIPE_WIDTH
        || BIRD_X > p[i].uc_pipe_pos_x && BIRD_X < p[i].uc_pipe_pos_x+PIPE_WIDTH){
            if(!(uc_bird_pos>p[i].uc_pipe_gap_pos_y && uc_bird_pos+BIRD_HEIGHT<p[i].uc_pipe_gap_pos_y+PIPE_GAP)){
                state = GAMEOVER;
            }
        }
    }
}

void resetBackBuffer(){
    for(int i = 0 ; i < HEIGHT ; i++){
        for(int j = 0 ; j < WIDTH/8 ; j++){
            back_buffer[i][j] = 0;
        }
    }
}

void vGameTask(void *pvParameters){
    // Initialize once BEFORE the loop
    TickType_t xLastWakeTime = xTaskGetTickCount();
    while (1){
        resetBackBuffer();
        if(state == MAINMENU){
            mainMenu();
            if(menu_rendered == 0){
                // Swap buffers before notifying render
                uint8_t (*tmp)[WIDTH/8] = front_buffer;
                front_buffer = back_buffer;
                back_buffer = tmp;
                xTaskNotifyGive(xRenderTaskH);  // Tell render new frame ready
                menu_rendered = 1;
            }
        }
        else if(state == PLAYING){
            updateBird();
            updatePipe();
            detectCollision();
            score++;
            // Swap buffers before notifying render
            uint8_t (*tmp)[WIDTH/8] = front_buffer;
            front_buffer = back_buffer;
            back_buffer = tmp;
            xTaskNotifyGive(xRenderTaskH);  // Tell render new frame ready
            vTaskDelayUntil(&xLastWakeTime,pdMS_TO_TICKS(66));
        }
        else if(state == GAMEOVER){
            gameOverMenu();
            if(gameOverMenu_rendered == 0){
                // Swap buffers before notifying render
                uint8_t (*tmp)[WIDTH/8] = front_buffer;
                front_buffer = back_buffer;
                back_buffer = tmp;
                xTaskNotifyGive(xRenderTaskH);  // Tell render new frame ready
                gameOverMenu_rendered = 1;
            }
        }
        
    }
}

void vRenderTask(void *pvParameters){
    for(;;){
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);  // wait for GameTask notification
        // Send the front buffer
        sendFrame();
    }
}

void vApplicationTickHook(void){

}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    // This function is called if a stack overflow is detected.
    // You can log, halt the system, blink an LED, etc.
    //vPrintString("Stack overflow in task: %s\n", pcTaskName);
    //taskDISABLE_INTERRUPTS();
    for (;;);  // Stay here to halt the system
}


void vApplicationMallocFailedHook(void){

}

static void prvSetupHardware(){
    SYST_CSR |= 1 << 2;             // Use System Clock for Systick

    // Enable GPIOB and GPIOC clock
    RCC_APB2ENR |= (1 << 3 | 1 << 4);            // Bit 3 = GPIOBEN Bit 4 = GPIOCEN

    // RST as Output
    GPIOB_CRL &= ~(3 << 4*RST);       // Clear MODE2 (output 10MHz)
    GPIOB_CRL |=  (1 << 4*RST);
    GPIOB_CRL &= ~(3 << (4*RST+2));   // Clear CNF2 (00) GPIO Push-pull
    // DCX (Data vs Command) as Output (LCD specific pin)
    GPIOB_CRL &= ~(3 << 4*DCX);       // Clear MODE2 (output 10MHz)
    GPIOB_CRL |=  (1 << 4*DCX);
    GPIOB_CRL &= ~(3 << (4*DCX+2));   // Clear CNF2 (00) GPIO Push-pullA
    // CS as Output
    GPIOB_CRH &= ~(3 << 4*(CS-8));       // Clear MODE2 (output 10MHz)
    GPIOB_CRH |=  (1 << 4*(CS-8));
    GPIOB_CRH &= ~(3 << (4*(CS-8)+2));   // Clear CNF2 (00) GPIO Push-pull
    // BLK (Backlight) as Output
    GPIOB_CRH &= ~(3 << 4*(BLK-8));       // Clear MODE2 (output 10MHz)
    GPIOB_CRH |=  (1 << 4*(BLK-8));
    GPIOB_CRH &= ~(3 << (4*(BLK-8)+2));   // Clear CNF2 (00) GPIO Push-pull

    // PC8 as input to control the bird
    GPIOC_CRH &= ~(3<<4*(8-SW));              // Clear MODE (Input)
    GPIOC_CRH &= ~(3<<(4*(8-SW)+2));        // Clear CNF
    GPIOC_CRH |= (2<<(4*(8-SW)+2));         // CNF = 10 Input with pull-up/pull-down
    // Pull up resistor used
    GPIOC_ODR |= 1<<SW;
}


void main(void)
{
    // Hardware Setup
    prvSetupHardware();
    setPin(BLK);
    spi_init();
    ST7735S_Init();
    fillScreen(0);
    
    // Task parameters
    TaskFunction_t pvTaskCode = vGameTask;    // Pointer to the function that implements the task
    const char * const pcName = "Game";     // Descriptive name of the task
    uint16_t usStackDepth = 128;                // Stack size 
    uint8_t pvParam_1 = 100;                    // Parameters passed in to the task
    UBaseType_t uxPriority = 1;                 // Task priority

    // Create Game task
    xTaskCreate(pvTaskCode, pcName, usStackDepth, (void*)&pvParam_1, uxPriority, &xGameTaskH);
    // Create Render task
    xTaskCreate(vRenderTask,"Render",usStackDepth,NULL,1,&xRenderTaskH);
    vTaskStartScheduler();

    while(1); // Should never reach here
}
