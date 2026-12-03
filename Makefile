CC      = gcc
CFLAGS  = -Wall -Wextra -g -pthread
OBJS    = main.o board.o game.o bot.o net.o netgame.o

dotsandboxes: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c *.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o dotsandboxes
