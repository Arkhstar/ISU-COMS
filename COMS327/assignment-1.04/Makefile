assignment1: assignment1.o heap.o
	gcc assignment1.o heap.o -o assignment1

assignment1.o: assignment1.c heap.h
	gcc assignment1.c -c -g -Wall -Werror

heap.o: heap.c heap.h
	gcc heap.c -c -g -Wall -Werror

clean:
	rm -f assignment1 *.o *~ core
