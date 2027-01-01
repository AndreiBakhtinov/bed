BLOOD ?= $(shell command -v blood 2>/dev/null || echo $(HOME)/.blood/bin/blood)
ARGS ?=

.PHONY: run build check test lint clean

run:
	$(BLOOD) run bed.main -- $(ARGS)

build:
	$(BLOOD) build bed.main -o bed

check:
	$(BLOOD) check

test:
	$(BLOOD) test --all-reaching

lint:
	$(BLOOD) lint

clean:
	rm -f bed
