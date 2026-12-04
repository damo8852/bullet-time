CC     = gcc
CFLAGS = -Wall -O2
SRC    = final.c shapes.c rooftop.c accessories.c water-tower.c neo.c bullets.c skyline.c code.c rain.c helicopter.c egg.c pigeons.c

ifeq ($(shell uname -s),Linux)
	LIBS = -lglut -lGLU -lGL -lm
else
	LIBS = -lfreeglut -lopengl32 -lglu32
endif

final: $(SRC) bullet.h
	$(CC) $(CFLAGS) -o final $(SRC) $(LIBS)

clean:
	rm -f final final.exe
