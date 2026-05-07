assignment1: root.o heap.o
	gcc root.o heap.o -o assignment1 -lncurses

root.o: root.c heap.h
	gcc root.c -c -g -Wall -Werror

heap.o: heap.c heap.h
	gcc heap.c -c -g -Wall -Werror

clean:
	rm -f assignment1 *.o *~ core
