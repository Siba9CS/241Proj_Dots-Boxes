
CC     = gcc
CFLAGS = -Wall -Wextra -g -pthread
OBJS   = main.o game.o net.o netgame.o  

game: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o game
