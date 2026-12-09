CC = gcc
CFLAGS = -Wall -Wextra -O2
LUA_INC = -I/usr/include/lua5.4
LUA_LIB = -llua5.4 -lm -ldl

all: libmylib.a libmylib.so shell


mylib_static.o: mylib.c mylib.h
	$(CC) $(CFLAGS) -c mylib.c -o mylib_static.o


libmylib.a: mylib_static.o
	ar rcs libmylib.a mylib_static.o


mylib_shared.o: mylib.c mylib.h
	$(CC) $(CFLAGS) -fPIC -c mylib.c -o mylib_shared.o


libmylib.so: mylib_shared.o
	$(CC) -shared -o libmylib.so mylib_shared.o


shell: shell.c mylib.h libmylib.so
	$(CC) $(CFLAGS) $(LUA_INC) shell.c -L. -lmylib -Wl,-rpath,'$$ORIGIN' $(LUA_LIB) -o shell

clean:
	rm -f *.o *.a *.so shell
