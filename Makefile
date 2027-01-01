BLOOD ?= $(shell command -v blood 2>/dev/null || echo $(HOME)/.blood/bin/blood)
ARGS ?=
VERSION ?= $(shell v=$$(git describe --tags --match 'v[0-9]*' --dirty 2>/dev/null); if test -n "$$v" && test "$${v#v}" != "$$v"; then printf '%s' "$$v"; else printf 'v%s' "$$(sed -n '/version:/{s/[^0-9.]//g;p;q}' package.blood)"; fi)

.PHONY: run build check test lint clean release-patch release-minor release-major

RELEASE_DRY_RUN ?= 0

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

release-patch: BUMP = patch
release-minor: BUMP = minor
release-major: BUMP = major

release-patch release-minor release-major: check test lint
	@set -eu; \
	if [ -n "$$(git status --porcelain)" ]; then echo "release: working tree is dirty; commit changes first" >&2; exit 1; fi; \
	latest=$$(git describe --tags --abbrev=0 --match 'v[0-9]*' 2>/dev/null || git describe --tags --abbrev=0 --match '[0-9]*' 2>/dev/null || true); \
	if [ -z "$$latest" ]; then latest=v0.0.0; fi; \
	prefix=; ver=$$latest; case "$$ver" in v*) prefix=v; ver=$${ver#v};; esac; \
	case "$$ver" in [0-9]*.[0-9]*.[0-9]*) ;; *) echo "release: cannot parse semver tag '$$latest'" >&2; exit 1;; esac; \
	major=$${ver%%.*}; rest=$${ver#*.}; minor=$${rest%%.*}; patch=$${rest#*.}; patch=$${patch%%[^0-9]*}; \
	case "$$major$$minor$$patch" in ''|*[!0-9]*) echo "release: cannot parse semver tag '$$latest'" >&2; exit 1;; esac; \
	case "$(BUMP)" in major) major=$$((major + 1)); minor=0; patch=0;; minor) minor=$$((minor + 1)); patch=0;; patch) patch=$$((patch + 1));; esac; \
	next="$${prefix}$${major}.$${minor}.$${patch}"; \
	if git rev-parse -q --verify "refs/tags/$$next" >/dev/null 2>&1; then echo "release: tag $$next already exists" >&2; exit 1; fi; \
	echo "release: $$latest -> $$next"; \
	if [ "$(RELEASE_DRY_RUN)" = "1" ]; then exit 0; fi; \
	git tag -a "$$next" -m "$$next"; \
	git push origin "refs/tags/$$next"
