# Linux / GCC (default):
#     make            # builds threesquare (OpenMP) and validate_s3 (reference)
#     make check      # engine self-check + independent b-file regression gate
# macOS / Apple Clang needs libomp (brew install libomp):
#     make CC=clang CFLAGS="-O3 -Wall -Xpreprocessor -fopenmp \
#         -I$(brew --prefix libomp)/include -L$(brew --prefix libomp)/lib -lomp"

CC      ?= cc
CFLAGS  ?= -O3 -Wall -march=native -flto -fopenmp
LDLIBS  ?= -lm

all: threesquare validate_s3

# fast OpenMP engine (descending-x search)
threesquare: threesquare.c
	$(CC) $(CFLAGS) -o threesquare threesquare.c $(LDLIBS)

# independent reference (ascending-x search, single-thread, no OpenMP)
validate_s3: validate_s3.c
	$(CC) -O2 -Wall -o validate_s3 validate_s3.c -lm

# Regression gate:
#   1. engine self-consistency vs full enumeration,
#   2. record locations from the engine vs the committed b-file fixture,
#   3. the independent ascending engine agrees (seeds, doubling, reduction).
check: threesquare validate_s3
	./threesquare --check 200000
	@echo "independent gate: record locations (k <= 70000) vs committed b-file"
	@./threesquare --records 70000 recs.tmp >/dev/null 2>&1
	@grep -v '^#' recs.tmp | awk '{print $$1}' > got.tmp
	@n=`wc -l < got.tmp`; head -n $$n ../sequences/spread-record-locations/b-file.txt | awk '{print $$2}' > want.tmp; \
	  diff got.tmp want.tmp >/dev/null && echo "b-file gate OK ($$n terms <= 70000)" \
	    || { echo "MISMATCH vs committed b-file"; exit 1; }
	@rm -f recs.tmp got.tmp want.tmp
	@echo "independent ascending engine cross-check to k = 2000:"
	./validate_s3 2000

clean:
	rm -f threesquare validate_s3 recs.tmp got.tmp want.tmp

.PHONY: all check clean
