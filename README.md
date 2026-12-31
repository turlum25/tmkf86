# tmkf86
tmkf86 (terribly made kernel for 8086) is a terribly handmade unix-like monolithic kernel for 8086 and over

# what does this kernel have?
- some posix syscalls
- full ide+fat16 support
- no kernel shell, at least
- posix shell at build/ide.img/BIN/SH
- multitasking
- actual individual users unlike jaguar
- whatever

# why i'm not using proper formatting in this repository

i'm just too lazy to press shift a lot atm, since this is just a side project and won't be my main focus unlike jaguar (turlum25/jaguar).

# is this fully handmade?

yes, but has fixes from ai.

# how long did this take me to make?

two days

# build

dependencies:
- nasm
- open watcom v2
- x86_64 computer
- qemu-system-i386
- linux or intel macos

run b.sh in the kernel folder. the kernel will automatically start up
that's it

# running programs

- compile .bin stuff at org 0x100 since this has a fixed program point
- put it anywhere in build/ide.img and profit

# screenshots

this is taken from copy.sh's v86 emulator:

<img width="584" height="362" alt="image" src="https://github.com/user-attachments/assets/5e6f3010-0408-40d0-9ac0-f5f0a228cf9d" />
<img width="582" height="361" alt="image" src="https://github.com/user-attachments/assets/c917e924-57f2-46f4-a528-c0ccaafa968d" />
<img width="587" height="362" alt="image" src="https://github.com/user-attachments/assets/371afeaa-16bc-47bb-994f-f0faf7d5223e" />

# users

- turlum25 (password: userpass)
- root (password: rootpass)
