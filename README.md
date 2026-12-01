# CHIP-8 emulator
TLDR: This is a simple CHIP-8 emulator that was written using C and use SDL2 for graphical rendering.
For people who is insterested in this, I will talk about this in more depth next section which include topics such as its features and architecture, as well as how to run it in your own computer.

## But what is CHIP-8?
CHIP-8 is an intepreted programming language originally developed in 1970s. It was served as a simple environment for programming games on computers at that era such as COSMAC VIP. For CHIP-8, there are many variations of it,
for example, there was an original CHIP-8, and there was SUPER CHIP which had been introduced in 1990 and has more opcodes than prior one. My emulator was leaned more into original CHIP-8 intepreter, however, there is also some
behavior that resembles SUPER CHIP in my code such as not incrementing I register by instruction 0xFX65 or 0xFX55 (I will elaborate more about this later)

## Picture of the code running a game from CHIP-8 ROM
![hi](https://i.postimg.cc/RFKfxXdt/si.png)
![yo](https://i.postimg.cc/R03KXMnp/si2.png)
