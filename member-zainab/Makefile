obj-m += schedinfo_g7.o

all:
	make -C /home/ubuntu/linux-6.8.12 M=$(PWD) CC=gcc-14 HOSTCC=gcc-14 modules

clean:
	make -C /home/ubuntu/linux-6.8.12 M=$(PWD) clean
