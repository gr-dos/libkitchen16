# What is particular to tests/scan (the Makefile includes this file): the
# data-driven programs link the reader of tests/scan/lib.

SCAN_DIR  := $(TEST)/scan
SCAN_DATA := $(foreach p,scan fscan,$(SCAN_DIR)/$(p).EXE $(TEST)/plus/scan/$(p).EXE)

$(SCAN_DATA): $(SCAN_DIR)/lib/sdata.obj

EXTRA_OBJS += $(SCAN_DIR)/lib/sdata.obj
