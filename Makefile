screenshot: main
	./main screenshot

run: main
	./main

main: main.c 
	gcc -Wall -Wextra -Wpedantic main.c -I/usr/include/libimobiledevice -limobiledevice-1.0 -lplist-2.0 -o main

mount:
	ideviceimagemounter mount ./16.6/16.6/DeveloperDiskImage.dmg
