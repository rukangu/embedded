target extended-remote localhost:3333
monitor halt
monitor program blinky.elf verify
monitor reset
break main