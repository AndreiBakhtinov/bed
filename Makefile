BLOOD ?= $(shell command -v blood 2>/dev/null || echo $(HOME)/.blood/bin/blood)
ARGS ?=
VERSION ?= $(shell v=$$(git describe --tags --match 'v[0-9]*' --dirty 2>/dev/null); if test -n "$$v" && test "$${v#v}" != "$$v"; then printf '%s' "$$v"; else printf 'v%s' "$$(sed -n '/version:/{s/[^0-9.]//g;p;q}' package.blood)"; fi)

.PHONY: run build check test lint clean

define with_version
	@set -eu; \
	orig=$$(mktemp); \
	cp src/build_info.blood "$$orig"; \
	trap 'cp "$$orig" src/build_info.blood; rm -f "$$orig"' EXIT; \
	printf 'namespace bed\n\npub const VERSION: str = "$(VERSION)"\n' > src/build_info.blood; \
	$(1)
endef

run: build
	./bed $(ARGS)

build:
	$(call with_version,$(BLOOD) build bed.main -o bed)

check:
	$(BLOOD) check

test:
	$(BLOOD) test --all-reaching

lint:
	$(BLOOD) lint

clean:
	rm -f bed
