VASM ?= vasmm68k_mot
VASMFLAGS ?= -m68000 -Fbin

SOURCES = qlfiles_asm qlfiles_defs.inc qlfiles_devices.inc qlfiles_directory.inc \
          qlfiles_window.inc qlfiles_format.inc qlfiles_selection.inc \
          qlfiles_actions.inc qlfiles_popup.inc qlfiles_menu.inc qlfiles_navigation.inc qlfiles_sidebar.inc \
          qlfiles_config.inc qlfiles_json.inc qlfiles_clipboard.inc qlfiles_transfer.inc \
          qlfiles_copy.inc qlfiles_transfer_ui.inc qlfiles_file.inc \
          qlfiles_associations.inc qlfiles_dialog.inc qlfiles_apps.inc qlfiles_open_with.inc

.PHONY: all clean
all: build/qlfiles

build/qlfiles: $(SOURCES) build/version.inc
	$(VASM) $(VASMFLAGS) -DQL_WRAPPED=1 -o $@ $<

build/qlfiles_raw: $(SOURCES) build/version.inc
	$(VASM) $(VASMFLAGS) -o $@ $<

build/version.inc: VERSION | build
	printf "        dc.b    'QL Files %s'\n" "$$(cat $<)" > $@

build:
	mkdir -p $@

clean:
	$(RM) build/qlfiles build/qlfiles_raw build/version.inc
