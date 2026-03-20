all:
	gcc main.c -o main
	gcc match.c -o match
	gcc logger.c -o logger

run:
	./main

clean:
	rm -f main match logger log.txt cmdfifo
