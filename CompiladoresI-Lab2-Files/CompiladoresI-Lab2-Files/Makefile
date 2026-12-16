CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic
SOURCES = src/Lexer.cpp src/Core.cpp src/Engine.cpp src/Conditional.cpp src/Parallel.cpp src/Continue.cpp
HEADERS = $(wildcard src/*.hpp)
BUILD ?= build
BLOCK ?= all
.PHONY: check clean

check: $(BUILD)/muestras
	@case '$(BLOCK)' in \
	    all) status=0; for b in ast sem runtime; do timeout 3s "$(BUILD)/muestras" "$$b" || status=1; done; exit $$status;; \
	    ast|sem|runtime) timeout 3s "$(BUILD)/muestras" '$(BLOCK)';; \
	    *) echo 'Usa BLOCK=ast, sem o runtime' >&2; exit 2;; \
	esac

$(BUILD)/muestras: $(SOURCES) $(HEADERS) tests/muestras.cpp
	@mkdir -p "$(BUILD)"
	TMPDIR="$(abspath $(BUILD))" $(CXX) $(CXXFLAGS) -Isrc $(SOURCES) tests/muestras.cpp -o "$@"

clean:
	rm -rf "$(BUILD)"
