# About This Project
TLDR: This is a simple CHIP-8 emulator that was written using C and use SDL2 for graphical rendering.<br>
This project was mainly developed to let me explore more about low-level programming, architecture of CPU, and implementation of fetch-decode-execute cycle of CPU of instruction from scratch.<br>
For people who is insterested in this, I will talk about this in more depth next section which include topics such as its features and architecture, as well as how to run it in your own computer.

## But what is CHIP-8?
CHIP-8 is an intepreted programming language originally developed in 1970s. It was served as a simple environment for programming games on computers at that era such as COSMAC VIP. For CHIP-8, there are many variations of it,
for example, there was an original CHIP-8, and there was SUPER CHIP which had been introduced in 1990 and has more opcodes than prior one. My emulator leaned more onto original CHIP-8 intepreter, however, there is also some behavior that resembles other variations such as leaving I register unchanged after the instruction 0xFX55 and 0xFx65 which associated with CHIP-48 and SUPER CHIP variation.

## Picture of the code running a game from CHIP-8 ROM
![hi](https://i.postimg.cc/RFKfxXdt/si.png)
![yo](https://i.postimg.cc/R03KXMnp/si2.png)

## Virtual Machine Specifications
In this section, I will explain the components of this project
### CPU components
- 16 8-bit general purpose registers ranging from **V0-VF** (VF is also used as a flag register which will turns 1 or 0 depends on the rule of each instruction)
- 1 16-bit index register **I** which points into memory address assigned by other registers
- 16-bit Program Counter register **PC** pointing to the next instruction in the memory. Starts at address 0x200 by default.
- 16-bit Stack Pointer **SP** points to stack, used for returning functions
- Stack used for storing 16-bit address

CPU execution rate on this program is 600Hz

### Memory Layout
Has 4kB (4096 bytes) of RAM with the following layout:<br>
| Address | Purpose |
| --- | --- |
| 0x000-0x1FF | Reserved |
| 0x050-0x09F | Character font data (Inside reserved area) |
| 0x200-0xFFF | Available memory for the program |

### Timers
- delayTimer which decrements at a rate of 60Hz until it reaches 0
- soundTimer which decrements at a rate of 60Hz as well
<code style="color : red">Currently, sound generation isn't connected to the audio</code>

### Others
- 640x320 monochromatic display (SDL2) using an array with the size of 64x32 (actual logical resolution)
- **keypad array** which stores the state of 16 CHIP-8 keypads

### Keyboard Mapping
| CHIP-8 Keypad | Keyboard |
| --- | --- |
| `1 2 3 C` | `1 2 3 4` |
| `4 5 6 D` | `Q W E R` |
| `7 8 9 E` | `A S D F` |
| `A 0 B F` | `Z X C V` |

## Build Instructions
For those who want to run their own ROM with this code, the requirements are
- GCC compiler
- SDL2 external library
- Windows with MSYS2 UCRT64 (for the current build setup)

### Installing SDL2 through MSYS2
```bash
pacman -S mingw-w64-ucrt-x86_64-SDL2
```

### Compile
```bash
gcc main.c chip8.c -o emulator.exe -lSDL2
```

### Run
```bash
./emulator.exe yourROMpath.ch8
```
Now, you should be able to see a window displaying a game from your ROM

<code style="color : name_color">Disclaimer: Different CHIP-8 variants and historical interpreters sometimes implement the same instruction differently. Some games also require extensions that this emulator doesn't implement.</code>

## Acknowledgement
This project was developed with a help of the following resource:
- [Guide to making a CHIP-8 emulator](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/) by Tobias V. Langhoff. Was used as a reference for understanding CHIP-8 architecture and instruction sets.
