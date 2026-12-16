	.set noreorder
#include "pspimport.s"
/* The few ARK-4 SystemControl functions the launcher needs (NIDs from ARK-4 libs/SystemCtrlForUser). */
	IMPORT_START "SystemCtrlForUser",0x40090000
	IMPORT_FUNC  "SystemCtrlForUser",0x2D10FB28,sctrlKernelLoadExecVSHWithApitype
	IMPORT_FUNC  "SystemCtrlForUser",0x2794CCF4,sctrlKernelExitVSH
	IMPORT_FUNC  "SystemCtrlForUser",0x5A35C948,sctrlSESetUmdFile
	IMPORT_FUNC  "SystemCtrlForUser",0xBC939DC1,sctrlSESetBootConfFileIndex
	IMPORT_FUNC  "SystemCtrlForUser",0x31C6160D,sctrlSESetDiscType
/* ARK-4 ArkCtrl (NIDs from ARK-4 libs/ArkCtrl) */
	IMPORT_START "ArkCtrl",0x40090000
	IMPORT_FUNC  "ArkCtrl",0xB00B1E55,sctrlArkGetConfig
	IMPORT_FUNC  "ArkCtrl",0x6EAFC03D,sctrlArkSetConfig
