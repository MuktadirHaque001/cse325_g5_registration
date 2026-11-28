CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -O0 -g -D_XOPEN_SOURCE=700 -Iinclude
LDFLAGS := -pthread -lrt

TARGET  := registration
SRCS    := src/main.c src/monitor.c src/ipc.c src/stats.c src/student.c src/auditor.c
OBJS    := $(SRCS:.c=.o)

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

src/%.o: src/%.c include/common.h include/monitor.h
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) -mode=atomic -students=32 -courses=20 -hot=0.3 -db-us=10 -seconds=2 -seed=325 -verbose

test: $(TARGET)
	./$(TARGET) -mode=global -students=16 -courses=10 -seconds=1 -seed=325 | grep "^CHECK "
	./$(TARGET) -mode=percourse -students=16 -courses=10 -seconds=1 -seed=325 | grep "^CHECK "
	./$(TARGET) -mode=atomic -students=16 -courses=10 -seconds=1 -seed=325 | grep "^CHECK "
	./$(TARGET) -mode=monitor -students=16 -courses=10 -seconds=1 -seed=325 | grep "^CHECK "

clean:
	rm -f $(TARGET) $(OBJS) audit.txt
	rm -f /dev/shm/cse325_g5_shm /tmp/cse325_g5_audit
