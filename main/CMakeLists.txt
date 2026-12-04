idf_component_register(SRCS "main.cpp" "catalog.cpp" "config.cpp" "logger.cpp" "menu.cpp" "store.cpp" "flashsync.cpp" "video.cpp" "fingerprint.cpp" "demo.cpp" "sdcard.cpp" "binfile.cpp" "swap.cpp" "ui.cpp" INCLUDE_DIRS "."
                       REQUIRES nvs_flash sdmmc fatfs arduino fabgl app_update bootloader_support spi_flash fatfs)
