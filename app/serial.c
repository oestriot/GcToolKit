#include <vitasdk.h>
#include <taihen.h>
#include <Packet.h>

#include "serial.h"
#include "io.h"
#include "log.h"


static int (* SceUsbSerial_0ACC8A92)() = NULL;
static int (* SceUsbSerial_2C08272C)() = NULL;


// TODO: figure out what these are so we can add to vitasdk;
void _find_serial_funcs() {
	PRINT_STR("Finding serial funcs ...\n");
	if(SceUsbSerial_0ACC8A92 == NULL) {
		int res = taiGetModuleExportFunc(
			"SceUsbSerial",
			0x2820117D,
			0x0ACC8A92,
			(uintptr_t*)&SceUsbSerial_0ACC8A92);
		PRINT_STR("module_get_export_func %x, SceUsbSerial_0ACC8A92: %p\n", res, SceUsbSerial_0ACC8A92);
		
	}
	
	if(SceUsbSerial_2C08272C == NULL) {
		int res = taiGetModuleExportFunc(
			"SceUsbSerial",
			0x2820117D,
			0x2C08272C,
			(uintptr_t*)&SceUsbSerial_2C08272C);
		PRINT_STR("module_get_export_func %x, SceUsbSerial_2C08272C: %p\n", res, SceUsbSerial_2C08272C);		
	}
}



int serial_begin_file_send(const char* filename, uint64_t file_size) {
	send_file_packet packet;
	memset(&packet, 0x00, sizeof(send_file_packet));

	packet.magic = SEND_FILE_MAGIC;
	strncpy(packet.filename, filename, sizeof(packet.filename)-1);
	packet.total_size = file_size;
	
	return sceUsbSerialSend(&packet, sizeof(send_file_packet) ,0,0xffffffff);;
}


int serial_send_file_patch(const char* filename, uint32_t offset, const void* data, uint32_t size) {
	patch_file_packet packet;

	if(size > sizeof(packet.patch_data)) size = sizeof(packet.patch_data);

	memset(&packet, 0x00, sizeof(patch_file_packet));

	packet.magic = PATCH_FILE_MAGIC;
	packet.offset = offset;
	packet.patch_size = size;
	
	memcpy(packet.patch_data, data, size);
	strncpy(packet.filename, filename, sizeof(packet.filename)-1);

	return sceUsbSerialSend(&packet, sizeof(send_file_packet) ,0,0xffffffff);
}


int serial_send_data(void* data, size_t data_sz) {
	size_t sent = 0;
	for(sent = 0; sent < data_sz;){
		sent += sceUsbSerialSend(data+sent, ((data_sz - sent > 0x10000) ? 0x10000 : data_sz - sent), 0, 0xffffffff);
	}
	
	return sent;
}

int serial_read_data(void* data, size_t data_sz) {
	size_t sent = 0;
	for(sent = 0; sent < data_sz;){
		sent += sceUsbSerialRecv(data+sent, ((data_sz - sent > 0x10000) ? 0x10000 : data_sz - sent), 0, 0xffffffff);
	}
	return sent;
}

int start_serial() {
	_find_serial_funcs();
	
	// ty PSM
	int res = sceUsbSerialStatus();
	PRINT_STR("Serial status: %x ...\n", res);

	if (res == 0x80244401) {
		res = sceUsbSerialStart();
		PRINT_STR("Start: %x\n", res);

		res = sceUsbSerialSetup(1);
		PRINT_STR("Setup: %x\n", res);
		
		if (res == 0x80244403) {
			
			res = SceUsbSerial_2C08272C();
			PRINT_STR("SceUsbSerial_2C08272C: %x\n", res);
			
			PRINT_STR("Start: %x\n", res);
			res = sceUsbSerialSetup(1);
		}
	}
	
	return res;
}

int term_serial() {
	_find_serial_funcs();
	PRINT_STR("Calling SceUsbSerial_2C08272C();\n");
	
	int res = SceUsbSerial_2C08272C();
	if(res < 0) return res;
	
	res = sceUsbSerialClose();
	if(res < 0) return res;
	
	return res;
}



uint8_t is_serial_avalibile() {
	if(sceKernelGetModel() == SCE_KERNEL_MODEL_VITATV) return 0; // no VitaTV;
	if(mount_uma() >= 0) return 0; // no USB.
	
	SceUdcdDeviceState state;
	sceUdcdGetDeviceState(&state);
	
	if (state.cable & SCE_UDCD_STATUS_CABLE_CONNECTED) {
	  return 1;
	}

	return 0;
}