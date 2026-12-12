target?=counter188_systick
TARGET?=$(target)
DISPLAY_STEP_HZ?=5
EXTRA_CFLAGS+=-DDISPLAY_STEP_HZ=$(DISPLAY_STEP_HZ)

vpath %.c src

all: flash

.PHONY: all flash clean build menu unbrick

include ./ch32v003fun/ch32v003fun.mk

flash: cv_flash

menu:
	@printf '\nCH32V003 188 Display Driver\n'; \
	printf '1) Build SysTick Firmware\n'; \
	printf '2) Build Mokxi Polling Firmware\n'; \
	printf '3) Flash SysTick Firmware\n'; \
	printf '4) Flash Mokxi Polling Firmware\n'; \
	printf '5) Clean Generated Firmware Files\n'; \
	printf '6) Unbrick Device (Erase Code Flash)\n'; \
	printf 'q) Quit\n'; \
	printf 'Selection: '; \
	read -r choice || exit 0; \
	case "$$choice" in \
		1) $(MAKE) build target=counter188_systick < /dev/null ;; \
		2) $(MAKE) build target=counter188_mokxi_polling < /dev/null ;; \
		3) $(MAKE) flash target=counter188_systick < /dev/null ;; \
		4) $(MAKE) flash target=counter188_mokxi_polling < /dev/null ;; \
		5) $(MAKE) clean < /dev/null ;; \
		6) $(MAKE) unbrick < /dev/null ;; \
		q|Q) printf 'Cancelled.\n' ;; \
		*) printf 'Invalid selection. Choose 1-6 or q.\n' >&2; exit 2 ;; \
	esac

clean:
	$(MAKE) cv_clean TARGET=counter188_systick
	$(MAKE) cv_clean TARGET=counter188_mokxi_polling

unbrick:
	./tools/minichlink -u
