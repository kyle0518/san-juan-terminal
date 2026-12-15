CC ?= cc
CFLAGS ?= -O2 -g
WARN = -std=c11 -Wall -Wextra -Wpedantic
HEADERS = header.h conio.h rules.h engine.h ui.h ai.h
ENGINE = func.c rules.c engine.c ai.c
SANFLAGS = -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie

.PHONY: all test sanitize evaluate clean
all: Sanjuan

Sanjuan: main.c $(ENGINE) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) main.c $(ENGINE) $(LDFLAGS) -o $@

tests/rules: tests/rules.c $(ENGINE) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -I. tests/rules.c $(ENGINE) $(LDFLAGS) -o $@

test: Sanjuan tests/rules
	./tests/rules
	python3 tests/cli.py ./Sanjuan

evaluate: Sanjuan
	python3 tests/evaluate.py ./Sanjuan

sanitize:
	$(CC) $(CPPFLAGS) $(SANFLAGS) $(WARN) main.c $(ENGINE) -o tests/sanjuan-san
	$(CC) $(CPPFLAGS) $(SANFLAGS) $(WARN) -I. tests/rules.c $(ENGINE) -o tests/rules-san
	./tests/rules-san
	python3 tests/cli.py ./tests/sanjuan-san

clean:
	$(RM) Sanjuan tests/rules tests/rules-san tests/sanjuan-san
