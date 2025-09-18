obj-m := raspdif_mod.o

raspdif_mod-objs := raspdif_main.o \
                    rpi_info_mod.o \
                    bcm283x.o \
                    bcm283x_clock.o \
                    bcm283x_dma.o \
                    bcm283x_gpio.o \
                    bcm283x_pcm.o \
                    spdif.o

EXTRA_CFLAGS += -I$(src)

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean