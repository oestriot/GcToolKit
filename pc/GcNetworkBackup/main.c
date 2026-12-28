#include <stdint.h>
#include <stdio.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <limits.h>
#include <inttypes.h>
#include <Packet.h>
#include "main.h"

#define IS_ASCII(c) (c < 0x7F)
#define IS_CODEPOINT_BEGIN(c) (!((c & 0x80) != 0) || ((c & 0X40) != 0))
#define IS_CODEPOINT_PART(c) !IS_CODEPOINT_BEGIN(c)
#define PRINT_ERROR(...) do { fprintf(stderr, __VA_ARGS__); goto error; } while(0)

#ifdef _WIN32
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

void* receive_packets(void* args) {	
	uintptr_t connection_fd = *(uintptr_t*)args;
	
	packet packet_data;
	memset(&packet_data, 0, sizeof(packet));
	while(1) {
		int rd = READ_SOCKET(connection_fd, &packet_data, sizeof(packet));
		if(rd <= 0) goto close;
		else if(rd == sizeof(packet)) { // check header size
			if(packet_data.magic == SEND_FILE_MAGIC) { // receive packet
				send_file_packet* sendfile = (send_file_packet*)&packet_data;
				
				sendfile->filename[sizeof(sendfile->filename)-1] = 0x00; // prevent buffer overflow
				remove_illegal_chars(sendfile->filename); // remove illegal chars from filename
				strncpy(LAST_FILENAME, sendfile->filename, sizeof(LAST_FILENAME)-1); // copy sendfile to last_filename 
				
				printf("Receiving ... %s ... %lu bytes.\n", sendfile->filename, sendfile->total_size);
				FILE* outfile_fd = fopen(sendfile->filename, "wb");
				if(outfile_fd != NULL) {
					uint64_t done = 0;
					do {
						uint64_t remain = (sendfile->total_size - done);
						rd = READ_SOCKET(connection_fd, work_buffer, remain < sizeof(work_buffer) ? remain : sizeof(work_buffer));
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
					
					printf("File ... %s ... received.\n", sendfile->filename);
					fclose(outfile_fd);
					
				}
			}
			else if(packet_data.magic == PATCH_FILE_MAGIC) { // patch packet
				patch_file_packet* patchfile = (patch_file_packet*)&packet_data;

				patchfile->filename[sizeof(patchfile->filename)-1] = 0x00; // prevent buffer overflow
				remove_illegal_chars(patchfile->filename); // remove illegal chars from filename
				strncpy(LAST_FILENAME, patchfile->filename, sizeof(LAST_FILENAME)-1); // copy sendfile to last_filename 
				
				printf("Patching ... %s ... %u bytes at 0x%"PRIx64"\n", patchfile->filename, patchfile->patch_size, patchfile->offset);
				
				FILE* patchfile_fd = fopen(patchfile->filename, "r+b");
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
	CLOSE_SOCKET(connection_fd);

}



int main(int argc, char *argv[])
{
#ifdef _WIN32
	setlocale(LC_ALL, ".UTF8");
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	SetFileApisToOEM();
#endif	

	unsigned short port = DEFAULT_PORT;
	if(argc >= 2){
		port = (unsigned short)atoi(argv[1]);		
	}
	
	printf("Listening on port %u\n", port);
	
	
	INIT_SOCKET();
	int listenFd = CREATE_SOCKET();
	BIND_SOCKET(listenFd, port);
	LISTEN_SOCKET(listenFd);

	while(1)
	{
		uintptr_t connection_fd = ACCEPT_SOCKET(listenFd);
		pthread_t thread_fd;
		pthread_create(&thread_fd, NULL, receive_packets, &connection_fd);
		sleep(1);
	}
	
	TERM_SOCKET();
}