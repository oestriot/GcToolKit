#include <vitasdk.h>
#include <string.h>
#include <GcToolKit.h>

static char tmp_error[0x20];

const char* get_error_msg(int error) {	
	switch(error) {
		case SIZE_IS_ZERO:
			return "Size is zero bytes";
		case SIZE_NOT_MATCH:
			return "Size does not match expected size";
		case SIZE_NO_SPACE:
			return "No space left";
		case SEEK_FAILED:
			return "Seek failed.";
		case FILE_NOT_FOUND:
			return "File not found.";
		case POINTER_WAS_NULL:
			return "A pointer specified was NULL";
		case INVALID_MAGIC:
			return "Invalid Magic Number";
		case SFO_TOO_MANY_ENTRIES:
			return "SFO file has too many entries";
		case KEYS_VERIFY_P18_FAILED:
			return "Failed to verify Packet 18 Key";
		case KEYS_VERIFY_P20_FAILED:
			return "Failed to verify Packet 20 Key";
		case KEYS_NOT_CAPTURED:
			return "CMD56 Keys have not yet been captured.";
		case KERNEL_MODULE_FAILED_START:
			return "Kernel module failed to start";
		case TOTAL_FILES_LESS_THAN_EQ_0:
			return "Directory contained no files.";
		case SERIAL_CONNECTION_FAILED:
			return "Serial Connection failed.";
		case OUT_OF_MEMORY:
			return "Out of Memory";
		case UNSUPPORTED_OPERATION:
			return "The operation is unsupported.";
		case DEVICE_WHITELIST_FAILED:
			return "Operating is Write, but destination is not a gamecard, aborting to prevent a brick!";
		case OK:
			return "Operation completed successfully.";
		// SCE
		case SCE_USBSERIAL_TIMED_OUT: 
			return "USB Serial timed out.";
		case SCE_USBSERIAL_ALREADY_SETUP:
			return "USB Serial already setup.";
		case SCE_USBSERIAL_BUSY:
			return "USB Serial busy.";
		default:
			_sceErrorGetExternalString(tmp_error, error);
			return (const char*)tmp_error;
	}
}