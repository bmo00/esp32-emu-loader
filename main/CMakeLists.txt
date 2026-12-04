idf_component_register(SRCS "main.cpp" "catalog.cpp" "config.cpp" "logger.cpp" "menu.cpp" "store.cpp" "flashsync.cpp" "video.cpp" "fingerprint.cpp" "sha256.cpp" "demo.cpp" "sdcard.cpp" "board.cpp" "zxkeyboard.cpp" "binfile.cpp" "swap.cpp" "screen.cpp" "ui.cpp" INCLUDE_DIRS "."
                       REQUIRES driver nvs_flash sdmmc fatfs arduino fabgl app_update bootloader_support spi_flash fatfs)
