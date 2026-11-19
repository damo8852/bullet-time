CC     = gcc
CFLAGS = -Wall -O2
SRC    = final.c shapes.c rooftop.c accessories.c water-tower.c neo.c

ifeq ($(shell uname -s),Linux)
	LIBS = -lglut -lGLU -lGL -lm
else
	LIBS = -lfreeglut -lopengl32 -lglu32
endif

final: $(SRC) bullet.h
	$(CC) $(CFLAGS) -o final $(SRC) $(LIBS)

# regenerate the *.bmp textures
textures: texgen.c
	$(CC) $(CFLAGS) -o texgen texgen.c -lm
	./texgen

clean:
	rm -f final final.exe texgen texgen.exe
