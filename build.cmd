@echo off
cd /d "%~dp0"
set "PATH=D:\CodeBlocks\MinGW\bin;%PATH%"
gcc -std=c11 -Wall -Wextra -O2 player.c -o Player.exe -mwindows -lwinmm -lcomdlg32
