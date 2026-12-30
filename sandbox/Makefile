.PHONY: force

CC=clang
CFLAGS += -g -O0 -fno-omit-frame-pointer -O0 -fsanitize=address,undefined -Wall -Werror -Wextra  
#CFLAGS += -g -O0 -fsanitize=address -fno-omit-frame-pointer
#LDFLAGS += -fsanitize=address

all: squee-add-row squee-read-database squeectl

clean:
	rm -f file.db file2.db smoke.db squee-structures.o unit/test-squee-structures squeectl squee-add-row squee-create-table squee-read-database smoke/test-squee-database
	rm -fr *.dSYM
	cd smoke && rm -fr *.dSYM

squee-structures.o: force
	${CC} ${CFLAGS} -c squee-structures.c

squeectl: force squee-structures.o
	${CC} $@.c ${CFLAGS} squee-structures.o -o $@

squee-read-database: force squee-structures.o
	${CC} $@.c ${CFLAGS} squee-structures.o -o $@

squee-add-row: force squee-structures.o
	${CC} $@.c ${CFLAGS} squee-structures.o -o $@

squee-create-table: force squee-structures.o
	${CC} $@.c ${CFLAGS} squee-structures.o -o $@

row: squee-add-row
	./squee-add-row John Doe 42 4.25 file.db

print: squee-read-database
	./squee-read-database file.db

test: all
	./create-database.sh
	./create-table-1.sh
	./create-table-2.sh
	#./add-row.sh
	# ./squee-read-database file.db
	#diff file.db data/file.db

unit/test-squee-structures: squee-structures.o
	${CC} ${CFLAGS} -I. $@.c squee-structures.o -o $@

smoke/test-squee-database: squee-structures.o force
	${CC} ${CFLAGS}  -I. $@.c squee-structures.o -o $@

unit: unit/test-squee-structures
	# lldb ./unit/test-squee-structures
	./unit/test-squee-structures

smoke: smoke/test-squee-database
	#lldb ./smoke/test-squee-database
	./smoke/test-squee-database

lib:
	clang ${CFLAGS} -fPIC -c squee-structures.c -o squee-structures.o
	clang -shared -o libsquee.so squee-structures.o

smoke/test-save-row: squee-structures.o force
	${CC} ${CFLAGS} -I. $@.c squee-structures.o -o $@

test-save-row: smoke/test-save-row
	./smoke/test-save-row
