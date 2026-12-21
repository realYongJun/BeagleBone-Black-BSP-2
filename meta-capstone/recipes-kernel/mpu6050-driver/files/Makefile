obj-m := mpu6050_iio.o

KERNEL_SRC ?= /lib/modules/$(shell uname -r)/build
SRC := $(CURDIR)

all:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC) modules

modules_install:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC) modules_install

clean:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC) clean
