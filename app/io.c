#include <stdint.h>
#include <stdlib.h>
#include <vitasdk.h>
#include <string.h>

#include "device.h"
#include "io.h"
#include "log.h"
#include "err.h"
#include <GcToolKit.h>

// check a partition is actually usable not just present.
int check_partition(const char* partition) {
	if(file_exist(partition)) {
		PRINT_STR("Partition: %s exists\n", partition);
		if(read_first_filename(partition, NULL, 1) >= SCE_OK) {
			PRINT_STR("Read first filename passed: %s\n", partition);
			return 1;
		}
	}
	return 0;
}

int file_exist(const char* path) {
	SceIoStat stat;
	int res = sceIoGetstat(path, &stat);
	PRINT_STR("file_exist(%s) = %x\n", path, res == SCE_OK);
	if(res >= SCE_OK) return 1;
	else return 0;
}

int wait_for_partition(char* partiton) {
	for(int i = 0; i < 30; i++) {
		if(file_exist(partiton)) break;
		sceKernelDelayThread(5000);
	}
	return file_exist(partiton);
}

int get_files_in_folder(char* folder, char* out_filenames, int* total_folders, SearchFilter* filter, size_t max_files) {
	int res = -1;
	
	// get total folder count
	*total_folders = 0;
	memset(out_filenames, 0x00, MAX_PATH * max_files);
	
	// read file list 
	int dfd = sceIoDopen(folder);
	PRINT_STR("sceIoDopen dfd: %x\n", dfd);
	if(dfd < 0) ERROR(dfd);

	SceIoDirent ent;
	
	for(int i = 0; i < max_files; i++) {
		int res = sceIoDread(dfd, &ent);
		PRINT_STR("sceIoDread res: %x\n", res);
		if(res < 0) ERROR(res);
		if(res == 0) break;
		if(ent.d_name[0] == 0) break;
		
		if(filter != NULL) {
			// ensure file is above a certain size
			if(ent.d_stat.st_size > filter->max_filesize) {
				PRINT_STR("%s is too big\n", ent.d_name);
				continue;
			}
			
			// match only files
			if(filter->file_only && SCE_S_ISDIR(ent.d_stat.st_mode)) {
				PRINT_STR("%s is directory\n", ent.d_name);
				continue;				
			}
			
			// match only specific file extension
			if(filter->match_extension[0] != '*') {
				size_t dir_name_length = strlen(ent.d_name);
				size_t extension_length = strlen(filter->match_extension);

				PRINT_STR("dir_name_length = %x\n", dir_name_length);
				PRINT_STR("extension_length = %x\n", extension_length);
				
				if( strcasecmp (ent.d_name + (dir_name_length - extension_length), filter->match_extension) != 0 ) {
					PRINT_STR("%s is not extension: %s\n", ent.d_name, filter->match_extension);
					continue;
				}
			}
		}
		PRINT_STR("%s passed all filter checks\n", ent.d_name);
		
		strncpy(out_filenames + (*total_folders * MAX_PATH), ent.d_name, MAX_PATH-1); 					
		PRINT_STR("ent.d_name: %s\n", ent.d_name);

		*total_folders += 1;
		PRINT_STR("total_folders: %x\n", *total_folders);
	}
	
	res = sceIoDclose(dfd);
	PRINT_STR("sceIoDclose: %x\n", res);
	if(res > 0) ERROR(res);
	
	return 0;
	error:
	PRINT_STR("Error case reached: %x\n", res);
	if(dfd >= 0) sceIoDclose(dfd);
	return res;	
}

int read_first_filename(const char* path, char* output, size_t out_size) {
	int res = -1;
	int dfd = sceIoDopen(path);
	if(dfd < 0) ERROR(dfd);
	
	SceIoDirent ent;
	res = sceIoDread(dfd, &ent);
	if(res >= 0 && output != NULL) {
		strncpy(output, ent.d_name, out_size);
	}
	
error:
	if(dfd >= 0) sceIoDclose(dfd);
	return res;	
}

void remove_illegal_chars(char* str) {
	// remove illegal characters from file name
	size_t len = strlen(str);
	for(size_t i = 0; i < len; i++) {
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



void umount_app() {
	sceAppMgrUmount("app0:");
	sceAppMgrUmount("savedata0:");
}

int mount_partition(int id, const char *path, int permission) {
  uint8_t buf[0x100];
  memset(buf, 0x00, sizeof(buf));

  int res =  _vshIoMount(id, path, permission, buf);
  PRINT_STR("_vshIoMount: %x %s %i = 0x%x\n", id, path, permission, res);
  
  return res;
}

int mount_uma() {
	sceUsbServAccessoryActivate();
	return mount_partition(0xF00, NULL, 2); // mount uma0
}

int mount_xmc() {
	return mount_partition(0xE00, NULL, 2); // mount xmc
}

int mount_ux0() {
	return mount_partition(0x800, NULL, 2); // mount grw0
}

int mount_imc() {
	return mount_partition(0xD00, NULL, 2); // mount imc
}

int mount_gro0() {
	return mount_partition(0x900, NULL, 1); // mount gro0
}

int mount_grw0() {
	return mount_partition(0xA00, NULL, 2); // mount grw0
}


void umount_ux0() {
	vshIoUmount(0x800, 0, 0, 0);
	vshIoUmount(0x800, 1, 0, 0);
}


void umount_gro0() {
	vshIoUmount(0x900, 0, 0, 0);
	vshIoUmount(0x900, 1, 0, 0);
}

void umount_grw0() {
	vshIoUmount(0xA00, 0, 0, 0);
	vshIoUmount(0xA00, 1, 0, 0);
}

void umount_uma0() {
	sceUsbServAccessoryDeactivate();
	vshIoUmount(0xF00, 0, 0, 0);
	vshIoUmount(0xF00, 1, 0, 0);
}

void umount_xmc0() {
	vshIoUmount(0xE00, 0, 0, 0);
	vshIoUmount(0xE00, 1, 0, 0);
}

void umount_imc0() {
	vshIoUmount(0xD00, 0, 0, 0);
	vshIoUmount(0xD00, 1, 0, 0);
}


void umount_external_devices() {
	umount_uma0();
	umount_xmc0();		
}

void mount_gamecart() {
	if(device_exist(BLOCK_DEVICE_GRO0) && !file_exist("gro0:")) {
		PRINT_STR("Mounting: gro0\n");
		int res = mount_gro0();
		if(res >= 0) wait_for_partition("gro0:");		
	}

	if(device_exist(BLOCK_DEVICE_GRW0) && !file_exist("grw0:")) {
		PRINT_STR("Mounting: grw0\n");
		int res = mount_grw0();
		if(res >= 0) wait_for_partition("grw0:");
	}
}

void mount_external_devices() {
	int res = mount_uma();
	if(res >= 0) wait_for_partition("uma0:");
	
	res = mount_xmc();
	if(res >= 0) wait_for_partition("xmc0:");	
}

uint64_t get_file_size(const char* filepath) {
	SceIoStat stat;
	int res = sceIoGetstat(filepath, &stat);
	if(res >= 0) return stat.st_size;
	return 0;
}

int read_file(const char* path, void* data, size_t size) {
	int res = -1;
	SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0777);
	if(fd > 0) {
		res = sceIoRead(fd, data, size);
		if(res < 0) goto error;
		if(res != size) ERROR(SIZE_NOT_MATCH);
	}
	
error:
	sceIoClose(fd);
	return res;
	
}

int write_file(const char* path, const void* data, size_t size) {
	int res = -1;
	
	make_directories_excluding_last(path);

	SceUID wfd = sceIoOpen(path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
	if(wfd < 0) ERROR(wfd);
	
	if(wfd > 0) {
		res = sceIoWrite(wfd, data, size);
		if(res < 0) goto error;
		if(res != size) ERROR(SIZE_NOT_MATCH);
	}
	
error:
	sceIoClose(wfd);
	return res;
	
}

int copy_file(const char* path, const char* new_path) {
	int res = 0;
	uint64_t file_size = get_file_size(path);
	char* data = malloc(file_size);
	
	if(data != NULL) {
		if(read_file(path, data, file_size) != file_size) ERROR(file_size);
		if(write_file(new_path, data, file_size) != file_size) ERROR(file_size);
	}
error:	
	if(data != NULL) free(data);
	return res;
}


uint64_t get_free_space(const char* device) {
	uint64_t free_space = 0;
	SceIoDevInfo info;
    memset(&info, 0, sizeof(SceIoDevInfo));
	 
	// host0 will always report as 0 bytes free
	if(strcmp("host0:", device) == 0) return 0xFFFFFFFFFFFFFFFFull;
	
	int res = sceIoDevctl(device, 0x3001, NULL, 0, &info, sizeof(SceIoDevInfo));
	PRINT_STR("sceIoDevctl(%s) = 0x%x\n", device, res);
	
	// TODO: figure out why this error happens. 
	if(res == 0x80010030) return 0xFFFFFFFFFFFFFFFFull;

	free_space = info.free_size;
	
	PRINT_STR("free_space: %llx\n", free_space);
	return free_space;
}

void change_extension(char* path, size_t path_length, const char* new_extension) {
	size_t len = strlen(path);
	if(len > path_length) len = path_length;
	
	for(size_t i = 0; i < len; i++) {
		if(path[i] == '.') {
			strncpy(path + i, new_extension, path_length - i);
			break;
		}
	}
	return;
}

int extract_dirname(const char* path, char* dir_name, size_t dir_name_length) {
	strncpy(dir_name, path, dir_name_length-1);
	
	int last_slash = 0;
	for(int i = 0; i < strlen(path); i++) {
		if(path[i] == '/' || path[i] == '\\') last_slash = i;
	}
	
	dir_name[last_slash] = 0;
	return last_slash;
}

void make_directories(const char* path) {
	if(file_exist(path)) return;
	
	char dir_name[MAX_PATH];
	memset(dir_name, 0x00, sizeof(dir_name));
	

	for(int i = 0; i < strlen(path); i++) {
		if(path[i] == '/' || path[i] == '\\') {
			memset(dir_name, 0, sizeof(dir_name));
			strncpy(dir_name, path, i);

			if(!file_exist(dir_name)){
				PRINT_STR("Creating Directory: %s\n", dir_name);
				sceIoMkdir(dir_name, 0777);
			}	
		}
	}
	
	sceIoMkdir(path, 0777);
}

void make_directories_excluding_last(const char* filepath) {
	char dir_name[MAX_PATH];
	extract_dirname(filepath, dir_name, sizeof(dir_name));
	make_directories(dir_name);
}
