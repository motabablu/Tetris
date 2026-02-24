# Tetris for Landtiger (NXP LPC1768)

A high-performance, bare-metal implementation of the classic Tetris game developed for the **Landtiger NXP LPC1768 (ARM Cortex-M3)** development board.

## 🎮 Overview

This repository contains a full implementation of Tetris, designed to run either on the physical Landtiger board or within the Keil µVision emulator.

### Core Gameplay Specifications

* 
**Grid:** A $20\times10$ playable field.


* 
**Tetrominoes:** Full implementation of all seven classic shapes (I, O, T, J, L, S, Z).


* 
**Controls:** * **Joystick:** Left/Right for movement, Up for $90^{\circ}$ clockwise rotation.


* 
**Soft Drop:** Holding Joystick Down doubles the current falling speed.


* 
**Hard Drop:** Pressing **KEY2** instantly places the piece.




* 
**Game States:** Managed via **KEY1** (Start/Pause/Reset).



---

## 🛠️ Technical Features

### Advanced Hardware Integration

* 
**Variable Speed (ADC):** The falling speed is dynamically adjusted from 1 to 5 squares/second using the onboard **potentiometer**.


* 
**Real-Time Audio:** Background music and sound effects are processed via the onboard speaker (available on physical hardware).


* **Interrupt Driven:** System timing and user inputs are handled via the **VIC (Vectored Interrupt Controller)** to ensure low-latency responsiveness.

### Game Mechanics & Logic

* 
**Powerups:** Spawns every 5 cleared lines.


* 
**Clear Half:** Instantly removes the bottom half of the field.


* 
**Slow Down:** Reduces speed to 1 square/second for 15 seconds.




* 
**Random Malus:** To increase difficulty, every 10 cleared lines, a new partially filled line is injected at the bottom.


* 
**Scoring System:** * Placement: 10 points.


* Single Line: 100 points.


* Tetris (4 lines): 600 points.





---

## 📂 Project Structure

* `src/`: Core game logic and state machine.
* `drivers/`: LCD, ADC, Joystick, and Speaker drivers for LPC17xx.
* `system/`: Startup code (`startup_LPC17xx.s`) and system configuration.

---

## 🚀 How to Run

1. **Environment:** Requires **Keil µVision** with the Landtiger board support package.
2. **Compilation Target:** * Use `SW_Debug` for the emulator.
* Switch to the hardware target for the physical board to enable Audio/PWM features.
3. **Setup:** Ensure the potentiometer and buttons are configured in the emulator settings as shown in the project documentation.
