CC = mpicc
CFLAGS = -Wall -O2
TARGET = game

all: $(TARGET)

$(TARGET): game.c
	$(CC) $(CFLAGS) -o $(TARGET) game.c

clean:
	rm -f $(TARGET)
