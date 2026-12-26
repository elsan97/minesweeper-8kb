CC = clang
CFLAGS = -Os -s -fno-asynchronous-unwind-tables -fno-ident
LDFLAGS = -fuse-ld=mold -lX11
TARGET = minesweeper

all: $(TARGET)

$(TARGET): minesweeper.c
	$(CC) $(CFLAGS) minesweeper.c -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)
