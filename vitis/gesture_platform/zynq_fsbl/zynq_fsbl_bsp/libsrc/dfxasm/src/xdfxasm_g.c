#include "xdfxasm.h"

XDfxasm_Config XDfxasm_ConfigTable[] __attribute__ ((section (".drvcfg_sec"))) = {

	{
		"xlnx,dfx-axi-shutdown-manager-1.0", /* compatible */
		0x40020000 /* reg */
	},
	{
		"xlnx,dfx-axi-shutdown-manager-1.0", /* compatible */
		0x40030000 /* reg */
	},
	 {
		 NULL
	}
};