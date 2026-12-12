# The inflate code (tinfl) of the copy of miniz in ESP-IDF, compiled here instead of the one in the ROM
# of the ESP32: ROM code reading buffers in PSRAM gets corrupted data on chips of revision 1, which
# need the PSRAM cache workaround that only compiled code has. Its tinfl_decompress takes the place of
# the ROM one.
set(miniz_dir ${IDF_PATH}/components/esptool_py/esptool/flasher_stub)

idf_component_register(SRCS "${miniz_dir}/miniz.c" "main.cpp" "catalog.cpp" "emulators.cpp" "text.cpp" "nvsread.cpp" "logos.cpp" "versions.cpp" "config.cpp" "logger.cpp" "menu.cpp" "store.cpp" "flashsync.cpp" "video.cpp" "fingerprint.cpp" "sha256.cpp" "demo.cpp" "sdcard.cpp" "board.cpp" "zxkeyboard.cpp" "input.cpp" "capture.cpp" "layout.cpp" "pad.cpp" "hid.cpp" "bt.cpp" "btshare.cpp" "netmem.cpp" "binfile.cpp" "swap.cpp" "screen.cpp" "ui.cpp" "vddsdio.cpp" "nvsedit.cpp" "stats.cpp" "fault.c" "faultlog.cpp" "themes.cpp"
                       "net/net_main.cpp" "net/netui.cpp" "net/wifi.cpp" "net/web.cpp" "net/files.cpp" "net/update.cpp" "net/zipedit.cpp" "net/releases.cpp" "net/github.cpp" "net/offers.cpp" "net/manifest.cpp" "net/updates.cpp" "net/osk.cpp" "net/qrcodegen.c" INCLUDE_DIRS "." "net" "${miniz_dir}/include"
                       LDFRAGMENTS "linker.lf"
                       REQUIRES ulp esp_wifi esp_netif esp_http_server esp_http_client esp-tls mbedtls mdns driver nvs_flash sdmmc fatfs arduino fabgl app_update bootloader_support spi_flash fatfs bt btstack bluepad32)

# miniz.c is used as it is, with its warnings
set_source_files_properties(${miniz_dir}/miniz.c PROPERTIES COMPILE_OPTIONS "-w")

# The page goes compressed (gzip, about a quarter of its size): every browser accepts it
set(page_gz ${CMAKE_CURRENT_BINARY_DIR}/page.html.gz)
add_custom_command(OUTPUT ${page_gz}
                   COMMAND ${PYTHON} -c "import gzip,sys; open(sys.argv[2],'wb').write(gzip.compress(open(sys.argv[1],'rb').read(),9,mtime=0))"
                           ${CMAKE_CURRENT_SOURCE_DIR}/net/page.html ${page_gz}
                   DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/net/page.html VERBATIM)
add_custom_target(page_gz DEPENDS ${page_gz})
add_dependencies(${COMPONENT_LIB} page_gz)
target_add_binary_data(${COMPONENT_LIB} ${page_gz} BINARY)

# Test build (tools/build_nopsram.sh): the same loader, with the PSRAM chip not found
if(LOADER_TEST_NO_PSRAM)
  target_sources(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../tools/test_nopsram.c")
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_spiram_init")
endif()

# Test build: Bluetooth started before the request of the page, to measure its memory (main.cpp)
if(LOADER_TEST_BLUETOOTH)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE LOADER_TEST_BLUETOOTH=1)
endif()

# The panic handler of ESP-IDF, with fault.c before it: where a fault happened goes to the log
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_panic_handler")
