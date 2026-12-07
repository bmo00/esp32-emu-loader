# Test data

- `nvs-sample.bin`: an NVS partition of 24 KB made by ESP-IDF from `nvs-sample.csv`, read by
  `testNvsRead` (`tests/test.cpp`) and by `tools/nvs_dump.py`. The value of `pairs` is 3000 bytes of
  0xAB (a blob over two pages). To make it again, with the Python of ESP-IDF:

      python "$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py" \
        generate nvs-sample.csv nvs-sample.bin 0x6000

  after putting `ab` 3000 times as the value of `pairs` in the CSV.
