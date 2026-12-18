CC = gcc
CFLAGS = -O2 -Wall -Wextra -std=c11

moteur.exe: moteur.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	del moteur.exe