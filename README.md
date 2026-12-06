# PassGuard

PassGuard is a C++ program with a simple window that rates how strong a password is. It was built for my C++ class.

## What it does
- Checks a password's length and character types (uppercase, lowercase, numbers, symbols)
- Rates it Weak, Medium, or Strong and gives tips to improve it
- Warns if the password is on a list of 10,000 common passwords
- Generates random passwords
- Checks a whole file of passwords at once

## Files
- gui_main.cpp: the window and buttons (uses raylib)
- passguard_logic.h: the scoring and password generator
- common_passwords.txt: list of common passwords (from SecLists, MIT license)
- test_passwords.txt: sample file to try the file check

## How to run (Windows)
1. Install raylib from raylib.com
2. Put all the files in one folder
3. Compile: g++ gui_main.cpp -o passguard_gui.exe -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
4. Run: ./passguard_gui.exe

## AI use
I used Claude to help write and debug the code.
