# CHIP-8

![CHIP-8 emulator running Tictac](screenshots/Tictac.png)


# Info about the project
This is an emulator of CHIP-8 made in C and using the SDL2 graphics library. This project replicates the 
virtual machine's architecture and also handles the execution of programs written for the system.

# What is CHIP-8 
CHIP-8 is an interpreted language and a virtual machine created by Joseph Weisbecker in 1977.
It was designed to use less memory than other programming languages at the time while still being easier to read than machine code.
CHIP-8 as a language was made to make programming games easier.

# CHIP-8's virtual machine had the following specs :
- 4kB of memory 
- 16 8-bit registers 
- A stack for subroutines that could store up to 12 levels of nesting
- 2 8-bit timers that counted down at 60 Hz, those being the delay timer and the sound timer 
- 16 keys for input, those being 0-F 
- A display with 64 x 32 resolution that was monochrome 

This version of the emulator implements all of the CHIP-8 system outside of the sound player. This is due to the fact that CHIP-8 only played one sound
and it didn't seem necessary to implement, in fact it would be quite time consuming to make a sound player for just one sound. Despite that the logic 
of the sound timer is still there for future proofing purposes.

# How to use 
On a linux system :
- Download Chip8.c
- Open the terminal at the location you downloaded the file at 
- Then you will need to compile the program, you can name it whatever you want but i will use chip8 as the name on the following examples
- Run the command "gcc Chip8.c -o chip8 -lSDL2"
- To use the emulator you need to get some ROM files for the chip8 system , you can find some testing ROMS in the roms folder of this repository
- Once you have a ROM file you need to run "./chip8 <path_of_rom_file>", if the ROM file is in the same folder as chip8 then you can just write the name of the file

### Side note 
If you don't have SDL2 installed you need to run this command before compiling the program : "sudo apt install libsdl2-dev"

# Information about input keys 
The following is the list of keyboard keys that correspond to chip8's keys: 
| Keyboard | CHIP-8 |
| :---: | :---: |
| `1` | `1` |
| `2` | `2` |
| `3` | `3` |
| `4` | `C` |
| `Q` | `4` |
| `W` | `5` |
| `E` | `6` |
| `R` | `D` |
| `A` | `7` |
| `S` | `8` |
| `D` | `9` |
| `F` | `E` |
| `Z` | `A` |
| `X` | `0` |
| `C` | `B` |
| `V` | `F` |

# references 
- [Guide to making a CHIP-8 emulator](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/#fetchdecodeexecute-loop) by Tobias V. Langhoff
- [Writing a CHIP-8 Emulator](https://austinmorlan.com/posts/chip8_emulator/) by Austin Morlan
- Test ROMs come from [JamesGriffin's CHIP-8-Emulator repository](https://github.com/JamesGriffin/CHIP-8-Emulator) and are part of the public domain
 

