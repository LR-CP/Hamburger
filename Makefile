obj-m += hamburger.o

all:
	make module
	make test

module:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
	rm -rf ./main

test:
	gcc main.c -o main

install:
	sudo insmod ./hamburger.ko
	sudo chmod 666 /dev/hamburger

uninstall:
	sudo rmmod ./hamburger.ko