#ifndef SERIAL_H


// forward decls;
int sceUsbSerialClosePort();


int serial_begin_file_send(const char* filename, uint64_t file_size);
int serial_send_file_patch(const char* filename, uint32_t offset, const void* data, uint32_t size);

int serial_send_data(void* data, size_t data_sz);
int serial_read_data(void* data, size_t data_sz);

void serial_wait_for_connect();

int start_serial();
int term_serial();

uint8_t is_serial_avalibile();

#endif