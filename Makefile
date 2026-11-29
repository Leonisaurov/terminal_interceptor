DEV		?= FALSE
ARGS	?=
AR	?= ar
CFLAGS	?= -fPIC -Wall -Wextra
ifneq (${DEV}, FALSE)
	ifeq (${DEV},GDB)
		CFLAGS += -g
	endif
	CFLAGS += -Wall -Ddebug
endif

SRCS	=$(wildcard *.c)
OBJS	=$(SRCS:.c=.o)

%.o: %.c
	$(CC) -c -o $@ $< $(CFLAGS)

run-test: 
	$(MAKE) -C test run ARGS=$(ARGS) DEV=$(DEV)

build-test:
	$(MAKE) -C test build $(ARGS) DEV=$(DEV)

LIB := libterminal_interceptor.a

build-lib: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $(OBJS)

tests/unit/test_pty: tests/unit/test_pty.c $(LIB)
	$(CC) $(CFLAGS) -I. tests/unit/test_pty.c $(LIB) -o $@

test: tests/unit/test_pty
	./tests/unit/test_pty

clean:
	rm -rfv $(OBJS) $(LIB) tests/unit/test_pty

.PHONY: build-lib test clean
