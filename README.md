## Flappy Bird on STM32F103 (FreeRTOS)

A minimalist, real-time, pixel-rendered Flappy Bird clone running on an STM32F103 MCU using FreeRTOS, double buffering, and a monochrome software framebuffer rendered to an ST7735S 132×132 SPI LCD.

This project focuses on bare-metal game design, task scheduling, software rendering, and embedded systems programming without relying on graphics libraries.

### Demo
![Demo](/assets/Menu.png)
![Demo](/assets/Gameplay.png)


### Features
- FreeRTOS-based game loop
- 1-bit monochrome framebuffer, rendered to RGB565 LCD
- Double buffering to eliminate tearing
- Fully functional Flappy Bird gameplay
- Scrolling pipes with adjustable speed & gap size
- Input handling for bird flap
- ST7735S SPI LCD driver (manual pixel-by-pixel push)

### Project Structure
```
/
├── port/
│   ├── startup.s
│   ├── c_startup.c
│   ├── FreeRTOSConfig.h
│   ├── main.c
│   ├── main.h
│   ├── lcd.c
│   ├── lcd.h
│   ├── spi.c
│   ├── spi.h
│   ├── main.map
│   ├── link.ld
│   └── Makefile
├── FreeRTOS-Kernel/
│   ├── include/
│   ├── portable/
│   ├── queue.c
│   ├── tasks.c
│   └── ...
└── README.md
```

### Hardware Requirements
- STM32F103C8 / STM32F103RCT or similar
- ST7735S 132×132 SPI TFT display
- One push-button (bird flap)
- SPI interface pins
- Optional: SWD programmer/debugger

### Software Requirements
- FreeRTOS
- ARM GCC / arm-none-eabi toolchain (or STM32CubeIDE)

### Gameplay Overview
- Tap button to make the bird flap upward
- Pipes scroll from right to left
- Passing a pipe increases score
- Collision with pipe or ground → Game Over
- Simple menu → Play → Game Over → Reset

### Rendering Pipeline
1. Game Task updates:
    - Bird position
    - Pipe movement
    - Collision detection
    - Game state (menu, playing, game over)
2. Render Task draws into back_buffer
3. Buffers are swapped, and front_buffer is sent to LCD by sendFrame()
4. Each bit of the framebuffer is expanded to a 16-bit RGB565 pixel

### Build and Flash
Using ST-LINK Debugger
```bash
make all
make flash
```

### Core Concepts Demonstrated
- Cooperative & preemptive scheduling with FreeRTOS
- Task separation (Game vs Render)
- Microcontroller framebuffer techniques
- Manual bit-to-pixel LCD conversion
- Efficient SPI pushing of frames
- Double buffering to avoid flicker/tearing

### Known Limitations
- Rendering uses blocking SPI writes (no DMA yet)
- Framebuffer is monochrome (1-bit), expanded to RGB565
- No sound output

### Planned Improvements
- DMA-based SPI frame transfer
- Color sprites for bird & pipes
- Improved font system
- Configurable difficulty settings

### License
This project is provided under an open-source MIT License unless otherwise noted.