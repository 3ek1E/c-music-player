@echo off
cd /d "%~dp0"
set "PATH=D:\CodeBlocks\MinGW\bin;%PATH%"
gcc -std=c11 -Wall -Wextra -Werror -fexec-charset=UTF-8 music_player.c -o music_player.exe
