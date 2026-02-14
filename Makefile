CC=gcc
CFLAGS=-O3 -Wall
TARGET=getdents

all: $(TARGET)

$(TARGET): getdents_unified.c
	$(CC) $(CFLAGS) getdents_unified.c -o $(TARGET)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	cp $(TARGET) ~/.local/bin/getdents_new
	ln -sf ~/.local/bin/getdents_new ~/.local/bin/getdents
	ln -sf ~/.local/bin/getdents_new ~/.local/bin/getdentsfp
	ln -sf ~/.local/bin/getdents_new ~/.local/bin/getdentsq
	ln -sf ~/.local/bin/getdents_new ~/.local/bin/getdentsqp
	ln -sf ~/.local/bin/getdents_new ~/.local/bin/getdentsf
	ln -sf ~/.local/bin/getdents_new ~/.local/bin/getdentsqn
