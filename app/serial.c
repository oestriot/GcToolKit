#include <vitasdk.h>
#include <taihen.h>
#include <Packet.h>

#include "serial.h"
#include "io.h"
#include "log.h"
#include "menu.h"
#include "ctrl.h"
#include "sha256.h"

#define SERIAL_DELAY 1000 * 1000 * 5
#define MAX_SERIAL_TRANS 0x10000

static uint16_t SEQUENCE = 0;

int serial_wait_for_connect() {
	SEQUENCE = 0;
	
	while(1) {
		if((get_key_noblock() & SCE_CTRL_CANCEL)) {
			return OP_CANCELED;
		}
		
		PRINT_STR("Send hello\n");
		packet helloPacket = { 0 };
		helloPacket.magic = HELLO_MAGIC;
		
		int send = sceUsbSerialSend(&helloPacket, sizeof(packet), 0, SERIAL_DELAY);
		if(send != sizeof(packet)) continue;

		PRINT_STR("Recv Reply\n");
		packet replyPacket = { 0 };
		int recv = sceUsbSerialRecv(&replyPacket, sizeof(packet), 0, SERIAL_DELAY);
		if(recv != sizeof(packet)) continue;
		
		if(replyPacket.magic == REPLY_MAGIC) {
			return OK;
		}

	}
}


int serial_begin_file_send(const char* filename, uint64_t file_size) {
	send_file_packet packet;
	memset(&packet, 0x00, sizeof(send_file_packet));

	packet.magic = SEND_FILE_MAGIC;
	strncpy(packet.filename, filename, sizeof(packet.filename)-1);
	packet.total_size = file_size;
	
	return sceUsbSerialSend(&packet, sizeof(send_file_packet), 0, SERIAL_DELAY);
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

	return sceUsbSerialSend(&packet, sizeof(send_file_packet), 0, SERIAL_DELAY);
}


int serial_send_data(void* data, size_t data_sz) {
	uint8_t success = 0;

	do { 
		data_header datahdr;
		datahdr.magic = DATA_MAGIC;
		datahdr.size = data_sz;
		datahdr.chk = 0;
		datahdr.seq = SEQUENCE;
		
		for(int i = 0; i < data_sz/sizeof(datahdr.chk); i++) {
			datahdr.chk += ((uint32_t*)data)[i];
		}
		
		int res = sceUsbSerialSend(&datahdr, sizeof(data_header), 0, SERIAL_DELAY);
		if(res < 0) return res;
		if(res != sizeof(data_header)) return res;
		
		for(int sent = 0; sent < data_sz;) {
			size_t to_send = (((data_sz - sent) > MAX_SERIAL_TRANS) ? MAX_SERIAL_TRANS : (data_sz - sent));
			res = sceUsbSerialSend(data+sent, to_send, 0, SERIAL_DELAY);
			if(res == to_send) { sent += res; }
			else { return res; };			
		}
		
		
		res = sceUsbSerialRecv(&success, sizeof(uint8_t), 0, SERIAL_DELAY);
		if(res < 0) return res;
		if(res != sizeof(uint8_t)) continue;
		
		if(success) {
			SEQUENCE++;
			return data_sz;
		}
		else {
			PRINT_STR("PC Reported error; resending ...\n");
			continue;
		}
	} while(1);
}

int serial_read_data(void* data, size_t data_sz) {
	size_t read = 0;
	for(read = 0; read < data_sz;){
		int res = sceUsbSerialRecv(data+read, ((data_sz - read > MAX_SERIAL_TRANS) ? MAX_SERIAL_TRANS : data_sz - read), 0, SERIAL_DELAY);
		
		if(res > 0) { read += res; }
		else { return res; }
	}
	return read;
}

int start_serial() {	
	// From PSM
	uint32_t res = sceUsbSerialStatus();
	PRINT_STR("sceUsbSerialStatus: %x ...\n", res);

	if (res == SCE_USBSERIAL_BUSY) {
		res = sceUsbSerialStart();
		PRINT_STR("sceUsbSerialStart: %x\n", res);

		res = sceUsbSerialSetup(1);
		PRINT_STR("sceUsbSerialSetup: %x\n", res);
		
		if (res == SCE_USBSERIAL_ALREADY_SETUP) {
			
			res = sceUsbSerialClosePort();
			PRINT_STR("SceUsbSerial_2C08272C: %x\n", res);
			
			res = sceUsbSerialSetup(1);
			PRINT_STR("sceUsbSerialSetup: %x\n", res);
		}
	}
	
	return res;
}


int term_serial() {
	int res = sceUsbSerialClosePort();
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