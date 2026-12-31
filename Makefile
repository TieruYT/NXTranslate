include $(DEVKITPRO)/libnx/switch_rules
.DEFAULT_GOAL := all
APP_TITLE := NX Translate
APP_AUTHOR := NX Translate
APP_VERSION := 0.20.18
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CXXFLAGS := $(ARCH) -std=gnu++20 -O2 -Wall -Wextra -Werror -D__SWITCH__ -ffunction-sections -fdata-sections -isystem $(LIBNX)/include -I$(PORTLIBS)/include -I$(PORTLIBS)/include/freetype2
LIBS := -Wl,--start-group -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -llz4 -lsodium -lturbojpeg -lfreetype -lharfbuzz -lpng -lbz2 -lz -lnx -Wl,--end-group
all: build/NXTranslate.nro
build/NXTranslate.elf: source/main.cpp source/version.hpp source/all_games.hpp source/nfsmw_pl.hpp source/fable_pl.hpp source/titles.hpp source/scan.hpp source/bridge.hpp source/installer.hpp source/reports.hpp source/test_plan.hpp source/game_build.hpp source/build_scan.hpp source/probe_report.hpp source/unity_sheets.hpp source/unity_tsv.hpp source/installer_ui.hpp source/batch.hpp source/compatibility.hpp source/batch_ui.hpp source/feed.hpp source/download.hpp source/online_ui.hpp source/update.hpp source/update_ui.hpp source/covers.hpp source/library.hpp source/official.hpp source/wonder.hpp source/ips_profiles.hpp source/language_ips.hpp source/local_pl.hpp source/local_assets.hpp source/flins.hpp source/ips_import.hpp source/local_metadata.hpp source/local_pak.hpp source/special.hpp source/special_dl.hpp Makefile
	mkdir -p build
	$(CXX) $(CXXFLAGS) -specs=$(LIBNX)/switch.specs -Wl,--gc-sections $< -L$(PORTLIBS)/lib -L$(LIBNX)/lib $(LIBS) -o $@
build/NXTranslate.nacp: Makefile
	mkdir -p build
	nacptool --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $@
build/NXTranslate.nro: build/NXTranslate.elf build/NXTranslate.nacp assets/official.txt assets/mozilla-ca.crt assets/LICENSE-certifi assets/catalog.snapshot Makefile
	@set -eu; bundle=$$(mktemp -d build/romfs.XXXXXXXX); \
	trap 'rm -f "$$bundle/online.txt" "$$bundle/cacert.pem" "$$bundle/LICENSE-certifi" "$$bundle/catalog.nxt"; rmdir "$$bundle"' EXIT; \
	cp assets/catalog.snapshot "$$bundle/catalog.nxt"; \
	cp assets/official.txt "$$bundle/online.txt"; \
	cp assets/mozilla-ca.crt "$$bundle/cacert.pem"; \
	cp assets/LICENSE-certifi "$$bundle/LICENSE-certifi"; \
	elf2nro $< $@ --icon=$(APP_ICON) --nacp=build/NXTranslate.nacp --romfsdir="$$bundle"
