"C:\Users\1\AppData\Local\Arduino15\packages\esp8266\tools\mklittlefs\3.1.0-gcc10.3-e5f9fec\mklittlefs.exe" -c ./extra/data -s 0xBE0000 -p 256 -b 4096 ./extra/littlefs.bin
esptool --chip esp32s3 --baud 921600 --before default_reset --after hard_reset write_flash -z --flash_mode dio --flash_freq 80m --flash_size 16MB 0x410000 ./extra/littlefs.bin
