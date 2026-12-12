# What is particular to tests/hdr (the Makefile includes this file): the
# opt-in programs are compiled with -DLIBC16_KITCHEN16 and only the standard
# headers. If libc16's <stdio.h> does not mention LIBC16_KITCHEN16 (libc16
# before gr-dos/libc16#62, such as the pinned 0.07), stubs generated from
# stub.h.in, which include libc16's header and then the part as #62
# specifies, come first on the include path; once libc16 supports it, the
# programs are compiled against libc16's own headers. The test is decided
# when the object is compiled, after libc16 has been fetched.

HDR_DIR   := $(TEST)/hdr
HDR_STUBS := $(HDR_DIR)/libc16-62
HDR_OPTIN := $(foreach p,optin optlib opttime optsfrst optkfrst optmixed optempty,$(HDR_DIR)/$(p).obj)
HDR_REAL   = $(shell grep -ls LIBC16_KITCHEN16 $(LIBC16_DIR)/include/stdio.h)

$(HDR_STUBS)/%.h: tests/hdr/stub.h.in $(LIBC16_DEP)
	mkdir -p $(@D)
	sed -e 's|@NAME@|$*|g' -e 's|@DIR@|$(abspath $(LIBC16_DIR))/include|g' $< > $@

$(HDR_OPTIN): tests/hdr/lib.h $(foreach h,stdio stdlib time,$(HDR_STUBS)/$(h).h)
$(HDR_OPTIN): TCFLAGS = $(if $(HDR_REAL),,-I$(HDR_STUBS)) $(WCFLAGS) -Itests/support -DLIBC16_KITCHEN16
$(HDR_DIR)/optmixed.obj: tests/hdr/mixed.c
$(HDR_DIR)/k16.obj $(HDR_DIR)/mixed.obj $(HDR_DIR)/pstdio.obj $(HDR_DIR)/pstdlib.obj: tests/hdr/lib.h
