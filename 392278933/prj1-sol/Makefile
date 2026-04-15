TARGETS = morse-encode morse-decode

all: $(TARGETS)

morse-encode: main.o morse.o file-utils.o
	gcc -g -Wall -std=gnu2x main.o morse.o file-utils.o -o morse-encode

morse-decode: morse-encode
	ln -s -f morse-encode morse-decode

main.o: main.c
	gcc -g -Wall -std=gnu2x -c main.c

morse.o: morse.c
	gcc -g -Wall -std=gnu2x -c morse.c

file-utils.o: file-utils.c
	gcc -g -Wall -std=gnu2x -c file-utils.c

clean:
	rm -f *.o morse-encode morse-decode
