main: main.c
	gcc -O2 -Wall -pthread -g main.c -o main

clean:
	rm -f main