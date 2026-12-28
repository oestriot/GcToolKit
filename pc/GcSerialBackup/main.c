#include <stdint.h>
#include <stdio.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <limits.h>
#include <sys/stat.h>
#include <inttypes.h>
#include <Packet.h>

#define SECTOR_SIZE (0x200)
#include "com.h"

#define IS_ASCII(c) (c < 0x7F)
#define IS_CODEPOINT_BEGIN(c) (!((c & 0x80) != 0) || ((c & 0X40) != 0))
#define IS_CODEPOINT_PART(c) !IS_CODEPOINT_BEGIN(c)

#define PRINT_ERROR(...) do { fprintf(stderr, __VA_ARGS__); goto error; } while(0)

#ifdef _WIN32
#define WIN32_MEAN_AND_LEAN 1
#include <windows.h>
FILE* fopen_utf8(const char* filename, const char* mode) {
	wchar_t wfname[0x1028] = { 0 };
	wchar_t wmode[0x1028] = { 0 };
	
	MultiByteToWideChar(CP_UTF8, 0, filename, strlen(filename), wfname, sizeof(wfname));
	MultiByteToWideChar(CP_UTF8, 0, mode, strlen(mode), wmode, sizeof(wfname));
	
	return _wfopen(wfname, wmode);
}
#define fopen fopen_utf8
#endif

static uint8_t work_buffer[(SECTOR_SIZE * 0x100) * 6] __attribute__((aligned(0x40))); 
static char LAST_FILENAME[0x1028] = { 0 };
static uint16_t SEQUENCE = 0;

void remove_illegal_chars(unsigned char* str) {
	int slen = strlen(str);	
	for(int i = 0; i < slen; i++) {
		// skip every byte that is part of a code point
		if(!IS_ASCII(str[i])) continue;
		
		if(str[i] == '/' ||
		str[i] == '\\' ||
		str[i] == ':' ||
		str[i] == '?' ||
		str[i] == '*' ||
		str[i] == '"' ||
		str[i] == '|' ||
		str[i] == '>' ||
		str[i] == '\n' ||
		str[i] == '\r' ||
		str[i] == '<')
			str[i] = ' ';		
	}
}

int search_for_vita(TTY_TYPE fd) {
	SEQUENCE = 0;
	
	while(1) {
		packet helloPacket;
		memset(&helloPacket, 0, sizeof(packet));

		int rd = READ_TTY(fd, &helloPacket, sizeof(packet));
		if(rd < 0) return rd;
		
		
		if(rd == sizeof(packet)) {

			if(helloPacket.magic == HELLO_MAGIC) {
				printf("Found PSVita ...\n");
			
				packet replyPacket;
				memset(&replyPacket, 0, sizeof(packet));
				replyPacket.magic = REPLY_MAGIC;
								
				rd = WRITE_TTY(fd, &replyPacket, sizeof(packet));
				
				if(rd == sizeof(packet)) {
					return 1;
				}
			}
		}
	}
	return 0;

}

inline uint32_t calc_checksum(const void* buffer, int sz) {
	uint32_t chk = 0;
	
	// calculate checksum of buffer ...
	for(int i = 0; i < sz/sizeof(chk); i++) {
		chk += ((uint32_t*)buffer)[i];
	}
	
	return chk;
}

int read_ecc(TTY_TYPE tty_fd, void* data, size_t data_sz) {
	while(1) {
		uint8_t success = 1;		
		data_header datahdr;
							
		// read data packet ...
		int pk = READ_TTY(tty_fd, &datahdr, sizeof(data_header));

		if(pk < 0) return pk;
		else if(pk != sizeof(data_header)) { success = 0; }
		else if(datahdr.magic != DATA_MAGIC) { success = 0; }
		else if(datahdr.size > data_sz) { success = 0; }
		
		// read buffer
		int rd = READ_TTY(tty_fd, data, datahdr.size);
		if(SEQUENCE != datahdr.seq) { success = 0; }
		else if(rd != datahdr.size) { success = 0; }
		else if(calc_checksum(data, rd) != datahdr.chk) { success = 0; }

		int wr = WRITE_TTY(tty_fd, &success, sizeof(uint8_t));
		if(wr != sizeof(uint8_t)) return wr;
		
		if(success) { SEQUENCE++; return rd; }
	}
						
}

void* receive_packets(TTY_TYPE tty_fd) {
	packet packet_data;
	memset(&packet_data, 0, sizeof(packet));
	while(1) {
		int rd = READ_TTY(tty_fd, &packet_data, sizeof(packet));
		if(rd <= 0) goto close;
		
		else if(rd == sizeof(packet)) { // check header size
			if(packet_data.magic == SEND_FILE_MAGIC) { // receive packet
				send_file_packet* sendfile = (send_file_packet*)&packet_data;
				
				sendfile->filename[sizeof(sendfile->filename)-1] = 0x00; // prevent buffer overflow
				remove_illegal_chars(sendfile->filename); // remove illegal chars from filename
				strncpy(LAST_FILENAME, sendfile->filename, sizeof(LAST_FILENAME)-1); // copy sendfile to last_filename 
				
				printf("Receiving ... %s ... %lu bytes.\n", LAST_FILENAME, sendfile->total_size);
				FILE* outfile_fd = fopen(LAST_FILENAME, "wb");
				if(outfile_fd != NULL) {
					uint64_t done = 0;
					do {

						rd = read_ecc(tty_fd, work_buffer, sizeof(work_buffer));
						if(rd <= 0) goto error;
						fwrite(work_buffer, rd, 1, outfile_fd);
						done += rd;

						printf("%u%% .. %uMiB / %uMiB ..  %"PRIu64" bytes received of %"PRIu64" total ..\r", 
							(uint32_t)(((float)done / (float)sendfile->total_size) * 100.0f), 
							(uint32_t)((float)done / 1048576.0f), 
							(uint32_t)((float)sendfile->total_size / 1048576.0f), 
							done, 
							sendfile->total_size
						);

						
					} while(done < sendfile->total_size);
					
					printf("\nFile ... %s ... received.\n", LAST_FILENAME);
					fclose(outfile_fd);
				}
			}
			else if(packet_data.magic == PATCH_FILE_MAGIC) { // patch packet
				patch_file_packet* patchfile = (patch_file_packet*)&packet_data;

				patchfile->filename[sizeof(patchfile->filename)-1] = 0x00; // prevent buffer overflow
				remove_illegal_chars(patchfile->filename); // remove illegal chars from filename
				strncpy(LAST_FILENAME, patchfile->filename, sizeof(LAST_FILENAME)-1); // copy patchfile to last_filename 

				printf("Patching ... %s ... %u bytes at 0x%"PRIx64"\n", LAST_FILENAME, patchfile->patch_size, patchfile->offset);
				
				FILE* patchfile_fd = fopen(LAST_FILENAME, "r+b");
				if(patchfile_fd != NULL) {
					int pos = fseek(patchfile_fd, patchfile->offset, SEEK_SET);
					
					if(pos == 0) {
						fwrite(patchfile->patch_data, patchfile->patch_size, 1, patchfile_fd);				
					}
					
					fclose(patchfile_fd);
				}
				
			}
			else PRINT_ERROR("Invalid packet magic: %x\n",  packet_data.magic);
		}
		else PRINT_ERROR("Header packet is incorrect size: %x\n", rd);
	}
error:
	fprintf(stderr, "Removing ... %s\n", LAST_FILENAME);
	remove(LAST_FILENAME);
close:
	CLOSE_TTY(tty_fd);

}

int main(int argc, char *argv[])
{
#ifdef _WIN32
	setlocale(LC_ALL, ".UTF8");
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	SetFileApisToOEM();
#endif	

	unsigned short port = 0;
	if(argc >= 2){
		port = (unsigned short)atoi(argv[1]);		
	}

	
	printf("Open COM%u\n", port);
	TTY_TYPE fd = OPEN_TTY(port);
	
	if(fd != NULL) {
		if(search_for_vita(fd)) {
			receive_packets(fd);
		}
		
	}

	
}