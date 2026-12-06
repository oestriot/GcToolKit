#include <vitasdkkern.h>
#include <taihen.h>
#include "log.h"

static SceUID ksceSblACMgrIsAllowUsbSerialHook = -1;
static tai_hook_ref_t ksceSblACMgrIsAllowUsbSerialRef;

static int return_1() {
	return 1;
}

void serial_patch() {
	PRINT_FUNC();

	// enable usb serial (i am PSM dev!)
	ksceSblACMgrIsAllowUsbSerialHook = taiHookFunctionImportForKernel(KERNEL_PID, 
		&ksceSblACMgrIsAllowUsbSerialRef, 
		"SceUsbSerial",
		0x9AD8E213, // SceSblACMgrForDriver
		0x062CAEB2, // ksceSblACMgrIsAllowUsbSerial
		return_1);
																
	PRINT_STR("ksceSblACMgrIsAllowUsbSerialHook 0x%04X\n", ksceSblACMgrIsAllowUsbSerialHook);
	PRINT_STR("ksceSblACMgrIsAllowUsbSerialRef 0x%04X\n", ksceSblACMgrIsAllowUsbSerialRef);
}

void serial_unpatch() {
	PRINT_FUNC();

	if(ksceSblACMgrIsAllowUsbSerialHook >= 0) 
		taiHookReleaseForKernel(ksceSblACMgrIsAllowUsbSerialHook, ksceSblACMgrIsAllowUsbSerialRef);
}