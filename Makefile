CC     = gcc
CFLAGS = -Wall -O2

ifeq ($(shell uname -s),Linux)
	LIBS = -lglut -lGLU -lGL -lm
else
	LIBS = -lfreeglut -lopengl32 -lglu32
endif

final: final.c
	$(CC) $(CFLAGS) -o final final.c $(LIBS)

clean:
	rm -f final final.exe
