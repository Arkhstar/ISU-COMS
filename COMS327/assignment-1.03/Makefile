assignment1: assignment1.o trainer.o world.o terrain.o queue_vec2.o heap.o
	gcc assignment1.o world.o terrain.o trainer.o queue_vec2.o heap.o -o assignment1

assignment1.o: assignment1.c trainer.h world.h terrain.h queue_vec2.h heap.h
	gcc assignment1.c -c -g -Wall -Werror

terrain.o: terrain.c terrain.h queue_vec2.h
	gcc terrain.c -c -g -Wall -Werror

queue_vec2.o: queue_vec2.c queue_vec2.h
	gcc queue_vec2.c -c -g -Wall -Werror

world.o: world.c world.h terrain.h queue_vec2.h
	gcc world.c -c -g -Wall -Werror

trainer.o: trainer.c trainer.h heap.h
	gcc trainer.c -c -g -Wall -Werror

heap.o: heap.c heap.h
	gcc heap.c -c -g -Wall -Werror

clean:
	rm -f assignment1 *.o *~ core
