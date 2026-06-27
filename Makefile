APP_NAME := Browservice-Viewer
BAR      := $(APP_NAME).bar

.PHONY: all build build-debug build-release package package-debug package-release clean distclean sign

all: package-release

build: build-release

build-debug:

build-release:

package: package-release

package-debug:
	blackberry-nativepackager -devMode -package $(BAR) bar-descriptor.xml

package-release:
	blackberry-nativepackager -devMode -package $(BAR) bar-descriptor.xml

clean:
	-rm -f $(BAR)

distclean: clean

sign:
	$(error Signing is intentionally disabled for this local make build)
