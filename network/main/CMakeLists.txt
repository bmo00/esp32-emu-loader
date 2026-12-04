set(shared ../../main)
idf_component_register(SRCS "net_main.cpp" "netui.cpp" "wifi.cpp" "web.cpp" "files.cpp" "update.cpp" "zipedit.cpp" "releases.cpp" "github.cpp" "offers.cpp" "updates.cpp"
                            "${shared}/screen.cpp" "${shared}/config.cpp" "${shared}/logger.cpp"
                            "${shared}/sdcard.cpp" "${shared}/board.cpp" "${shared}/zxkeyboard.cpp" "${shared}/video.cpp" "${shared}/binfile.cpp"
                            "${shared}/sha256.cpp" "${shared}/versions.cpp" "${shared}/flashsync.cpp" "${shared}/store.cpp"
                       INCLUDE_DIRS "." "${shared}"
                       EMBED_TXTFILES "page.html"
                       REQUIRES driver nvs_flash sdmmc fatfs arduino fabgl app_update bootloader_support spi_flash esp_wifi esp_netif
                                esp_http_server esp_http_client esp-tls mbedtls mdns)
# 16 colour screen: frees about 38 KB for HTTPS (see main/screen.h)
target_compile_definitions(${COMPONENT_LIB} PRIVATE SCREEN_VGA16)
