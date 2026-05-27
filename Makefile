all:
	gcc -Wall -Wextra -g server.c print_output.c -o server
clean:
	rm -f *.o server
