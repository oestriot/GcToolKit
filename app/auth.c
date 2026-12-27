#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <vitasdk.h>

#include "io.h"
#include "lock.h"
#include "device.h"

#include <GcToolKit.h>
#include "kernel.h"
#include "auth.h"
#include "err.h"
#include "log.h"
#include "fs.h"

int do_dump_cmd56_keys(char* output_file) {
	int res = OK;

	mount_external_devices();
	PRINT_FUNC();

	make_directories_excluding_last(output_file);
	FsChangeSize(sizeof(GcCmd56Keys));
	
	SceUID fd = FsOpen(output_file, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC);
	PRINT_STR("fd = %x\n", fd);
	if(fd < 0) ERROR(fd);
	
	GcCmd56Keys keys;
	kGetPerCartKeys(&keys);
	
	int wr = FsWrite(fd, &keys, sizeof(GcCmd56Keys));
	if(wr == 0) ERROR(SIZE_IS_ZERO);
	if(wr < 0) ERROR(wr);
	if(wr != sizeof(GcCmd56Keys)) ERROR(SIZE_NOT_MATCH);
	
	
error:
	if(fd >= 0) FsClose(fd);
	umount_external_devices();

	return res;
}


int do_dump_npdrm_keys(char* output_file) {
	int res = OK;

	mount_external_devices();
	PRINT_FUNC();
	
	make_directories_excluding_last(output_file);
	FsChangeSize(sizeof(GcNpdrmKeys));
	
	SceUID fd = FsOpen(output_file, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC);
	PRINT_STR("fd = %x\n", fd);
	if(fd < 0) ERROR(fd);
	
	GcNpdrmKeys keys;
	kGetNpdrmKeys(&keys);
	
	int wr = FsWrite(fd, &keys, sizeof(GcNpdrmKeys));
	if(wr == 0) ERROR(SIZE_IS_ZERO);
	if(wr < 0) ERROR(wr);
	if(wr != sizeof(GcNpdrmKeys)) ERROR(SIZE_NOT_MATCH);

error:
	if(fd >= 0) FsClose(fd);
	umount_external_devices();

	return res;
}





void wait_for_gc_auth() {
	PRINT_STR("waiting for authentication...\n");
	
	// enable emulated gamecart authentication
	PRINT_STR("enabling GcEmuMgr ...\n");
	kEnableGcEmuMgr();
	
	// reset the current gamecart if there is one already ...
	if( !kIsAuthenticated() && kIsMmcInserted() ) {
		PRINT_STR("resetting gamecart slot ...\n");
		kResetGc();
	}
	
	// wait for gamecart authentication ..
	while(!kIsAuthenticated()) {
		sceKernelDelayThread(1000 * 30); // 10ms
	};

	// revert to regular gc authentication ..
	PRINT_STR("disabling GcEmuMgr ...\n");
	kDisableGcEmuMgr();
	
	lock_gc();
	
	PRINT_STR("done ...\n");
}
