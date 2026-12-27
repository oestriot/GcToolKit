#include <sys/time.h>
#include <string.h>
#include <vitasdk.h>

#include "config.h"
#include "lock.h"
#include "device.h"
#include "io.h"

unsigned int SCE_CTRL_CONFIRM = SCE_CTRL_CROSS;
unsigned int SCE_CTRL_CANCEL = SCE_CTRL_CIRCLE;

static unsigned int buttons[] = {
	SCE_CTRL_SELECT,
	SCE_CTRL_START,
	SCE_CTRL_UP,
	SCE_CTRL_RIGHT,
	SCE_CTRL_DOWN,
	SCE_CTRL_LEFT,
	SCE_CTRL_LTRIGGER,
	SCE_CTRL_RTRIGGER,
	SCE_CTRL_TRIANGLE,
	SCE_CTRL_CIRCLE,
	SCE_CTRL_CROSS,
	SCE_CTRL_SQUARE,
};

// check what button is set as confirm (swap O/X for japanese)
void init_ctrl() {
	if(is_circle_confirm()) {
		SCE_CTRL_CONFIRM = SCE_CTRL_CIRCLE;
		SCE_CTRL_CANCEL = SCE_CTRL_CROSS;		
	}
	else {
		SCE_CTRL_CONFIRM = SCE_CTRL_CROSS;
		SCE_CTRL_CANCEL = SCE_CTRL_CIRCLE;		
	}
}

unsigned int get_key_noblock() {
	SceCtrlData pad;
	memset(&pad, 0, sizeof(pad));
	sceCtrlPeekBufferPositive(0, &pad, 1);
	
	return pad.buttons;
}

int get_key() {	
	unsigned int prev = 0;
	SceCtrlData pad;

	while (1) {
		memset(&pad, 0, sizeof(pad));
				
		sceCtrlPeekBufferPositive(0, &pad, 1);
		unsigned int new_buttons = prev ^ (pad.buttons &prev);
		prev = pad.buttons;
		for (int i = 0; i < sizeof(buttons)/sizeof(*buttons); ++i) {
			if (new_buttons & buttons[i]) {
				return buttons[i];
			}				
		}

		// this is a stupid hack, i hate this ...
		// if theres no gamecart inserted, just press cancel everywhere.
		if(is_gc_locked() && !device_exist(BLOCK_DEVICE_GC)) {
			return SCE_CTRL_CANCEL;
		}
				
		sceKernelDelayThread(1000 * 1); // 1ms
	}
}