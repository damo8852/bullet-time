CC     = gcc
CFLAGS = -Wall -O2

ifeq ($(shell uname -s),Linux)
	LIBS = -lglut -lGLU -lGL -lm
else
	LIBS = -lfreeglut -lopengl32 -lglu32
endif

final: final.c
	$(CC) $(CFLAGS) -o final final.c $(LIBS)

# regenerate the *.bmp textures
textures: texgen.c
	$(CC) $(CFLAGS) -o texgen texgen.c -lm
	./texgen

clean:
	rm -f final final.exe texgen texgen.exe
