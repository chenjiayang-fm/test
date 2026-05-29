/*!
	The information contained herein is the exclusive property of SONiX and
	shall not be distributed, or disclosed in whole or in part without prior
	permission of SONiX.
	SONiX reserves the right to make changes without further notice to the
	product to improve reliability, function or design. SONiX does not assume
	any liability arising out of the application or use of any product or
	circuits described herein. All application information is advisor and does
	not from part of the specification.

	\file		UI_BUCCU.c
	\brief		User Interface of BUC Center Unit (for High Speed Mode)
	\author		Hanyi Chiu
	\version	1.3
	\date		2020/06/24
	\copyright	Copyright (C) 2020 SONiX Technology Co., Ltd. All rights reserved.
*/
//------------------------------------------------------------------------------
#include "BSP.h"

#ifdef BSP_D_SNCC71_GM8285C_RX_V2

#include <string.h>
#include "UI_BUCCU[WSVGA].h"
#include "SF_API.h"
#include "EN_API.h"
#include "FWU_API.h"
#include "TIMER.h"
#include "VDO.h"
#include "Buzzer.h"
#include "PLY_API.h"
#include "REC_API.h"

#define osUI_SIGNALS	0x66

/**
 * Key event mapping table
 *
 * @param ubKeyID  			Key ID
 * @param ubKeyCnt 			Key count	(100ms per 1 count, ex.long press 5s, the count set to 50)
 * @param KeyEventFuncPtr 	Key event mapping to function
 */
const UI_KeyEventMap_t UiKeyEventMap[] =
{
	{NULL,				0,			NULL,						NULL},
	{AKEY_MENU, 		20,			UI_MenuKey, 				BUZ_PlaySingleSound},
	{AKEY_MENU, 		0,			UI_CameraSettingMenu1Key,	BUZ_PlaySingleSound},
	{AKEY_UP, 			0,			UI_UpArrowKey,				BUZ_PlaySingleSound},
	{AKEY_UP, 			30,			UI_FwUpgViaSdCard,   		NULL},
	{AKEY_DOWN, 		0,			UI_DownArrowKey,			BUZ_PlaySingleSound},
	{AKEY_DOWN, 		50,			UI_EngModeKey,				BUZ_PlaySingleSound},
	{AKEY_LEFT, 		0,			UI_LeftArrowKey,			BUZ_PlaySingleSound},
	{AKEY_LEFT, 		30,			UI_LeftArrowLongKey,		BUZ_PlaySingleSound},
	{AKEY_RIGHT, 		0,			UI_RightArrowKey,			BUZ_PlaySingleSound},
	{AKEY_RIGHT, 		30,			UI_EnPerDebugMode,			BUZ_PlaySingleSound},
	{AKEY_ENTER, 		0,			UI_EnterKey,				BUZ_PlaySingleSound},
	{AKEY_ENTER, 		20,			UI_CameraSettingMenu2Key, 	BUZ_PlaySingleSound},
#ifdef S2019A
	{AKEY_PS,			20,			UI_SetSPRfWorkCh,			NULL},
	{AKEY_PTT,			0,			UI_PushTalkKey,				NULL},
#else
	#ifdef A7130
	{AKEY_PS,			0,			UI_CamPowerSaveKey,			BUZ_PlaySingleSound},
	{AKEY_PS,			20,			UI_CuPowerSaveKey,			BUZ_PlaySingleSound},
	#else
	{AKEY_PS,			0,			NULL,						NULL},
	{AKEY_PS,			20,			NULL,						NULL},
	#endif
	{AKEY_PTT,			0,			UI_PushTalkKey,				NULL},
#endif	
	{PKEY_ID0, 			20,			NULL,						NULL},
};
static UI_State_t tUI_State;
static APP_State_t tUI_SyncAppState;
static UI_CamStatus_t tUI_CamStatus[CAM_4T];
static UI_CUSetting_t tUI_CuSetting;
const static UI_MenuFuncPtr_t tUI_StateMap2MenuFunc[UI_STATE_MAX] =
{
	[UI_DISPLAY_STATE]				= UI_DisplayArrowKeyFunc,
	[UI_MAINMENU_STATE] 			= UI_Menu,
	[UI_SUBMENU_STATE]  			= UI_SubMenu,
	[UI_SUBSUBMENU_STATE]  			= UI_SubSubMenu,
	[UI_SUBSUBSUBMENU_STATE]  		= UI_SubSubSubMenu,
	[UI_CAM_SEL_STATE]				= UI_CameraSelection,
	[UI_SET_VDOMODE_STATE]			= UI_ChangeVideoMode,
	[UI_SET_ADOSRC_STATE]			= UI_ChangeAudioSource,
	[UI_SET_CUPSMODE_STATE] 		= UI_CuPowerSaveModeSelection,
	[UI_SET_CAMECOMODE_STATE] 		= UI_CamPowerSaveModeSelection,
	[UI_CAMSETTINGMENU_STATE]		= UI_CameraSettingMenu,	
	[UI_SET_CAMCOLOR_STATE] 		= UI_CameraColorSetting,
	[UI_DPTZ_CONTROL_STATE]			= NULL,
	[UI_MD_WINDOW_STATE]			= NULL,
	[UI_PAIRING_STATE]				= UI_PairingControl,
	[UI_4TVIEWSEL_STATE]			= UI_Camera4tViewSelection,
	[UI_DUALVIEW_CAMSEL_STATE]  	= UI_CameraSelection4DualView,
	[UI_SDFWUPG_STATE]				= UI_FwUpgExecSel,
	[UI_RECFOLDER_SEL_STATE]		= UI_DCIMFolderSelection,
	[UI_RECFILES_SEL_STATE]			= UI_RecordFileSelection,
	[UI_RECPLAYLIST_STATE]      	= UI_RecordPlayListSelection,
	[UI_RECPLAYADOSRC_SEL_STATE]	= UI_RecordPlayAdoSrcSelection,
	[UI_RECPLAYDISPTYPE_SEL_STATE] 	= UI_PlayDispTypeSelection,
	[UI_PHOTOPLAYNRDY_STATE]		= NULL,
	[UI_PHOTOPLAYLIST_STATE]		= UI_PhotoPlayListSelection,
	[UI_SDCARDFMT_STATE]			= UI_SdCardFormatFunc,
	[UI_ENGMODE_STATE]				= UI_EngModeCtrl,
	[UI_SPRF_SEL_STATE]				= UI_sPRfChSelection,
};
static UI_MenuItem_t tUI_MenuItem;
static UI_SubMenuItem_t tUI_SubMenuItem[MENUITEM_MAX] =
{
	{CAMSSELCAM_ITEM,	CAMSITEM_MAX	},
	{PAIRCAM_ITEM,		PAIRITEM_MAX	},
	{RECMODE_ITEM,		RECITEM_MAX		},
	{NULL,				NULL			},
	{CAMERAMODE_ITEM, 	SETTINGITEM_MAX-1},
};
const UI_ReportFuncPtr_t tUiReportMap2Func[] =
{
	[UI_UPDATE_CAMSTS] 			= UI_UpdateCamStatus,
	[UI_VOX_TRIG]				= NULL,
	[UI_MD_TRIG]				= NULL,
	[UI_VOICE_TRIG]				= UI_VoiceTrigger,
};

const ADO_R2R_VOL tUI_VOLTable[] = {R2R_VOL_n45DB, R2R_VOL_n32p4DB, R2R_VOL_n26p2DB, R2R_VOL_n21p4DB, R2R_VOL_n14p6DB, R2R_VOL_n8p2DB};

osSemaphoreId osUI_CuSemId;
static UI_SubMenuCamNum_t tCamSelect;
static UI_CamViewSelect_t tCamViewSel;
static UI_PairingInfo_t tPairInfo;
static UI_ThreadNotify_t tosUI_Notify;
//static UI_CamNum_t tUI_CamEcoCamNum;
static UI_CamNum_t tUI_CamNumSel;
static UI_SdSts_t tUI_SdCardSts;
static uint32_t ulUI_LogoIndex;
static uint32_t ulUI_MonitorPsFlag[CAM_4T];
static uint8_t ubUI_CuStartUpFlag;
static uint8_t ubUI_PttStartFlag;
static uint8_t ubUI_ResetPeriodFlag;
static uint8_t ubUI_FastStateFlag;
static uint8_t ubUI_ShowTimeFlag;
static uint8_t ubUI_ScanStartFlag;
static uint8_t ubUI_RecSubMenuFlag;
static uint8_t ubUI_DualViewExFlag;
static uint8_t ubUI_StopUpdateStsBarFlag;
uint8_t *pUI_CamConnectFlag[CAM_STSMAX];
static uint8_t ubUI_DispChangeFlag;

//! Record
static void UI_OsdLoadingDisplayThread(void const *argument);
osThreadId osUI_OsdLdDispThdId;
osMessageQId osUI_OsdLdDispQueue;
osMessageQId osUI_RecRptQueue;
osSemaphoreId osUI_OsdLdStsUpdSem;
static UI_OsdLdDispSts_t tUI_OsdLdDispSts;
static UI_RecFoldersInfo_t tUI_RecFoldersInfo;
static UI_RecFilesInfo_t tUI_RecFilesInfo;
static UI_RecOsdImgDb_t tUI_RecOsdImgDB;
static OSD_IMGIDXARRARY_t tUI_RecOsdImgInfo;
static UI_RecPlayAct_t tUI_RecPlayAct;
static uint8_t ubUI_VdoRecChkFlag;
//! Functions Execute
static void UI_FuncsExecuteThread(void const *argument);
osThreadId osUI_FuncsExecThdId;
osMessageQId osUI_FuncsExecQue;
osMessageQId osUI_FuncsFinExecQue;
//! Performance Debug
#define MAX_DBG_ITEM	3
osMutexId osUI_PerDbgMutex;
static OSD_IMG_INFO tUI_PerDbgOsdImgInfo[17];
static uint32_t ulUI_FrameErrCnt[CAM_4T][MAX_DBG_ITEM];
static uint8_t ubUI_PerDebugEn;
#ifdef S2019A
static OSD_IMG_INFO tUI_LatyDbgOsdImgInfo[13];
static uint8_t ubUI_LatenyRptEn;
#endif
#define UI_HVIEW_ICON_XOFFSET		768	//! 748, 756, 768
//! For SPRF
static uint8_t ubUI_sPRfChSel;
//------------------------------------------------------------------------------
void UI_KeyEventExec(void *pvKeyEvent)
{
	static uint8_t ubUI_KeyEventIdx = 0;
	KEY_Event_t *ptKeyEvent;
	uint16_t uwUiKeyEvent_Cnt = 0, uwIdx;

	ptKeyEvent = (KEY_Event_t *)pvKeyEvent;
	uwUiKeyEvent_Cnt = sizeof UiKeyEventMap / sizeof(UI_KeyEventMap_t);
	if(ptKeyEvent->ubKeyAction == KEY_UP_ACT)
	{
		if((UI_DPTZ_CONTROL_STATE == tUI_State) &&
		   ((ptKeyEvent->ubKeyID == AKEY_UP)   || (ptKeyEvent->ubKeyID == AKEY_DOWN) ||
		    (ptKeyEvent->ubKeyID == AKEY_LEFT) || (ptKeyEvent->ubKeyID == AKEY_RIGHT)))
		{
			UI_DPTZ_KeyRelease(ptKeyEvent->ubKeyID);
			return;
		}
		if(((ubUI_KeyEventIdx) && (ubUI_KeyEventIdx < uwUiKeyEvent_Cnt)) ||
		   (ptKeyEvent->ubKeyID == AKEY_PTT))
		{
			if(ptKeyEvent->ubKeyID == AKEY_PTT)
				ubUI_PttStartFlag = FALSE;
			if(UiKeyEventMap[ubUI_KeyEventIdx].KeyEventFuncPtr)
			{
				UiKeyEventMap[ubUI_KeyEventIdx].KeyEventFuncPtr();
				if(UiKeyEventMap[ubUI_KeyEventIdx].pvKeyTone)
					UiKeyEventMap[ubUI_KeyEventIdx].pvKeyTone();
			}
		}
		ubUI_KeyEventIdx = 0;
		return;
	}
	for(uwIdx = 1; uwIdx < uwUiKeyEvent_Cnt; uwIdx++)
	{
		if((UI_DPTZ_CONTROL_STATE == tUI_State) &&
		   ((ptKeyEvent->ubKeyID == AKEY_UP)   || (ptKeyEvent->ubKeyID == AKEY_DOWN) ||
		    (ptKeyEvent->ubKeyID == AKEY_LEFT) || (ptKeyEvent->ubKeyID == AKEY_RIGHT)))
		{
			if(UI_DPTZ_KeyPress(ptKeyEvent->ubKeyID, uwIdx) == rUI_FAIL)
				continue;
			if(UiKeyEventMap[uwIdx].KeyEventFuncPtr)
			{
				UiKeyEventMap[uwIdx].KeyEventFuncPtr();
				if(UiKeyEventMap[ubUI_KeyEventIdx].pvKeyTone)
					UiKeyEventMap[ubUI_KeyEventIdx].pvKeyTone();
			}
			ubUI_KeyEventIdx = 0;
			break;
		}
		if((ptKeyEvent->ubKeyID  == UiKeyEventMap[uwIdx].ubKeyID) &&
		   (ptKeyEvent->uwKeyCnt == UiKeyEventMap[uwIdx].uwKeyCnt))
		{
			ubUI_KeyEventIdx = uwIdx;
			if((ptKeyEvent->uwKeyCnt) || (ptKeyEvent->ubKeyID == AKEY_PTT))
			{
				if(ptKeyEvent->ubKeyID == AKEY_PTT)
					ubUI_PttStartFlag = TRUE;
				if(UiKeyEventMap[ubUI_KeyEventIdx].KeyEventFuncPtr)
					UiKeyEventMap[ubUI_KeyEventIdx].KeyEventFuncPtr();
				if(UiKeyEventMap[ubUI_KeyEventIdx].pvKeyTone)
					UiKeyEventMap[ubUI_KeyEventIdx].pvKeyTone();
				ubUI_KeyEventIdx = (ptKeyEvent->ubKeyID == AKEY_PTT)?ubUI_KeyEventIdx:0;
			}
		}
	}
}
//------------------------------------------------------------------------------
void UI_OnInitDialog(void)
{
	if(NULL == osUI_OsdLdDispQueue)
	{
		osMessageQDef(UiLdDispQue, 10, uint16_t);
		osUI_OsdLdDispQueue = osMessageCreate(osMessageQ(UiLdDispQue), NULL);
	}
	if(NULL == osUI_RecRptQueue)
	{
		osMessageQDef(UiRecRptQue, 1, uint8_t);
		osUI_RecRptQueue = osMessageCreate(osMessageQ(UiRecRptQue), NULL);
	}
	if(NULL == osUI_OsdLdDispThdId)
	{
		osThreadDef(UiOsdLdDisp, UI_OsdLoadingDisplayThread, THREAD_PRIO_UIEVENT_HANDLER, 1, 512);
		osUI_OsdLdDispThdId = osThreadCreate(osThread(UiOsdLdDisp), NULL);
	}
	if(NULL == osUI_FuncsExecQue)
	{
		osMessageQDef(UiFuncExecQue, 300, UI_FuncExecMsg_t);
		osUI_FuncsExecQue = osMessageCreate(osMessageQ(UiFuncExecQue), NULL);
	}
	if(NULL == osUI_FuncsFinExecQue)
	{
		osMessageQDef(UiFuncsFinExecQue, 1, uint8_t);
		osUI_FuncsFinExecQue = osMessageCreate(osMessageQ(UiFuncsFinExecQue), NULL);
	}
	if(NULL == osUI_FuncsExecThdId)
	{		
		osThreadDef(UiFuncsExec, UI_FuncsExecuteThread, osPriorityNormal, 1, 8192);
		osUI_FuncsExecThdId = osThreadCreate(osThread(UiFuncsExec), NULL);
	}

	tCamViewSel.tCamViewType    = (VDO_DISP_TYPE == KNL_DISP_H)?H_VIEW:
								  (VDO_DISP_TYPE == KNL_DISP_QUAD)?QUAD_VIEW:
								  ((VDO_DISP_TYPE == KNL_DISP_DUAL_C) || (VDO_DISP_TYPE == KNL_DISP_DUAL_U))?DUAL_VIEW:SINGLE_VIEW;
	tCamViewSel.tCamViewPool[0] = ((VDO_DISP_TYPE == KNL_DISP_QUAD) || (VDO_DISP_TYPE == KNL_DISP_H))?CAM_4T:CAM1;
	tCamViewSel.tCamViewPool[1] = ((VDO_DISP_TYPE == KNL_DISP_DUAL_C) || (VDO_DISP_TYPE == KNL_DISP_DUAL_U))?CAM2:NO_CAM;

#if (BSP_RTC_TIMER_SEL == RTC_TIMER_INTERNAL)
	if(iRTC_SetBaseCalendar((RTC_Calendar_t *)(&tUI_CuSetting.tSysCalendar)) != RTC_OK)
		printd(DBG_ErrorLvl, "Calendar base setting fail!\n");
	if (((wRTC_ReadUserRam(RTC_RECORD_PWRSTS_ADDR) & 0xF) != RTC_PWRSTS_KEEP_TAG) &&
		((wRTC_ReadUserRam(RTC_RECORD_PWRSTS_ADDR) & 0xF) != RTC_WATCHDOG_CHK_TAG))
		RTC_SetCalendar((RTC_Calendar_t *)(&tUI_CuSetting.tSysCalendar));
#elif (BSP_RTC_TIMER_SEL == RTC_TIMER_EXTERNAL)
	RTC_PCF85063A_Calendar_t tCalendar;

	RTC_PCF85063A_GetCalendar((RTC_PCF85063A_Calendar_t *)(&tCalendar));
	tUI_CuSetting.tSysCalendar.uwYear 	= tCalendar.uwYear;
	tUI_CuSetting.tSysCalendar.ubMonth 	= tCalendar.ubMonth;
	tUI_CuSetting.tSysCalendar.ubDate	= tCalendar.ubDate;
	tUI_CuSetting.tSysCalendar.ubHour	= tCalendar.ubHour;
	tUI_CuSetting.tSysCalendar.ubMin	= tCalendar.ubMin;
	tUI_CuSetting.tSysCalendar.ubSec	= tCalendar.ubSec;
#endif

	OSD_LogoJpeg(ulUI_LogoIndex);
	GPIO->GPIO_O0 	= 0;
	GPIO->GPIO_O13 	= 0;
	BUZ_PlayPowerOnSound();
	ubUI_sPRfChSel = ubUI_sPRfChSel;
}
//------------------------------------------------------------------------------
void UI_StateReset(void)
{
	osSemaphoreDef(UiCuSem);
	osUI_CuSemId = osSemaphoreCreate(osSemaphore(UiCuSem), 1);
	osSemaphoreDef(UiOsdLdStsSem);
	osUI_OsdLdStsUpdSem = osSemaphoreCreate(osSemaphore(UiOsdLdStsSem), 1);	
	tosUI_Notify.thread_id	  	 = NULL;
	tosUI_Notify.iSignals	  	 = 0;
	ubUI_CuStartUpFlag		  	 = FALSE;
	ubUI_ResetPeriodFlag		 = FALSE;
	ubUI_FastStateFlag		 	 = FALSE;
	ubUI_ShowTimeFlag		 	 = FALSE;
	ubUI_PttStartFlag		  	 = TRUE;
	ubUI_ScanStartFlag    	  	 = FALSE;
	ubUI_DualViewExFlag		  	 = FALSE;
	ubUI_StopUpdateStsBarFlag 	 = FALSE;
    ubUI_DispChangeFlag          = FALSE;
	tUI_SdCardSts				 = UI_SD_CFM;
	osUI_OsdLdDispQueue		  	 = NULL;
	osUI_OsdLdDispThdId		  	 = NULL;
	osUI_RecRptQueue			 = NULL;
	tUI_OsdLdDispSts		  	 = UI_OSDLDDISP_OFF;
	osUI_FuncsExecThdId			 = NULL;
	osUI_FuncsExecQue			 = NULL;
	osUI_FuncsFinExecQue		 = NULL;
	ubUI_RecSubMenuFlag		  	 = FALSE;
	memset(&tUI_RecFoldersInfo, 0, sizeof(UI_RecFoldersInfo_t));
	memset(&tUI_RecFilesInfo,   0, sizeof(UI_RecFilesInfo_t));
	tUI_RecPlayAct.tRecAct 		 = UI_REC_STOP;
	tUI_RecPlayAct.tPlaySts 	 = UI_RECFILE_STOP;
	tUI_RecPlayAct.tSimFld       = KNL_REAL_FLD;
	ubUI_VdoRecChkFlag			 = TRUE;
	ubUI_PerDebugEn				 = FALSE;
#ifdef S2019A
	ubUI_LatenyRptEn			 = FALSE;
#endif
	ubUI_sPRfChSel				 = 0;
	osMutexDef(UiPerDbgMutex);
	osUI_PerDbgMutex 			 = osMutexCreate(osMutex(UiPerDbgMutex));
	tUI_State 		 		  	 = UI_DISPLAY_STATE;
	tUI_SyncAppState		  	 = APP_STATE_NULL;
	ulUI_LogoIndex			  	 = OSDLOGO_BOOT;
	tUI_MenuItem.ubItemIdx 	  	 = CAMERAS_ITEM;
	tUI_MenuItem.ubItemPreIdx 	 = CAMERAS_ITEM;
	UI_ResetSubMenuInfo();
	UI_ResetSubSubMenuInfo();
	if(tTWC_RegTransCbFunc(TWC_UI_SETTING, UI_RecvCamResponse, UI_RecvCamRequest) != TWC_SUCCESS)
		printd(DBG_ErrorLvl, "UI Setting 2-way command fail!\n");
	UI_LoadDevStatusInfo();
}
//------------------------------------------------------------------------------
void UI_UpdateFwUpgStatus(void *ptUpgStsReport)
{
	APP_StatusReport_t *pFWU_StsRpt = (APP_StatusReport_t *)ptUpgStsReport;
	OSD_IMG_INFO tOsdImgInfo;
	static UI_State_t tUI_PreState;

	switch(pFWU_StsRpt->ubAPP_Report[0])
	{
		case FWU_UPG_INPROGRESS:
            if(UI_REC_START == tUI_RecPlayAct.tRecAct)
                UI_VideoRecordingExec(UI_REC_STOP);
			if(TRUE == ubUI_PerDebugEn)
				UI_EnPerDebugMode();
			ubUI_StopUpdateStsBarFlag = TRUE;
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			UI_ClearStatusBarOsdIcon();
			UI_ClearCamConnectStatusFlag();
			OSD_Weight(OSD_WEIGHT_8DIV8);
			tOsdImgInfo.uwHSize  = uwOSD_GetHSize();
			tOsdImgInfo.uwVSize  = uwOSD_GetVSize();
			tOsdImgInfo.uwXStart = 0;
			tOsdImgInfo.uwYStart = 0;
			OSD_EraserImg1(&tOsdImgInfo);
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_FWUSTARTBG, 1, &tOsdImgInfo);
			tOSD_Img1(&tOsdImgInfo, OSD_UPDATE);
			tUI_PreState = tUI_State;
			tUI_State = UI_FWUPG_STATE;
			break;
		case FWU_UPG_SUCCESS:
		case FWU_UPG_FAIL:
		case FWU_UPG_DEVTAG_FAIL:
		{
			uint16_t uwImgIdx = (FWU_UPG_SUCCESS == pFWU_StsRpt->ubAPP_Report[0])?1:0;

			tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_FWUFAILED_ICON + uwImgIdx), 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			osDelay(2000);
			if(FWU_UPG_SUCCESS != pFWU_StsRpt->ubAPP_Report[0])
			{
				tOsdImgInfo.uwHSize  = uwOSD_GetHSize();
				tOsdImgInfo.uwVSize  = uwOSD_GetVSize();
				tOsdImgInfo.uwXStart = 0;
				tOsdImgInfo.uwYStart = 0;
				OSD_EraserImg1(&tOsdImgInfo);
			}
			ubUI_StopUpdateStsBarFlag = FALSE;
			tUI_State = tUI_PreState;
			break;
		}
		default:
		{
			uint8_t ubProgScaleIdx = (pFWU_StsRpt->ubAPP_Report[0] / pFWU_StsRpt->ubAPP_Report[1]);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_FWUPROG0P_ICON + ubProgScaleIdx), 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			if(100 == pFWU_StsRpt->ubAPP_Report[0])
				osDelay(1000);
			break;
		}
	}
}
//------------------------------------------------------------------------------
void UI_ChkPreviewCamSrc4UnBind(UI_CamNum_t tDelCam)
{
#ifdef RTC676x
	UI_CamNum_t tSwCamNum;

	if(tCamViewSel.tCamViewPool[0] == tDelCam)
	{
		for(tSwCamNum = CAM1; tSwCamNum < tUI_CuSetting.ubTotalCamNum; tSwCamNum++)
		{
			if((tSwCamNum != tDelCam) &&
			   (tUI_CamStatus[tSwCamNum].ulCAM_ID != INVALID_ID))
			{
				if(SINGLE_VIEW == tCamViewSel.tCamViewType)
				{
					tCamViewSel.tCamViewPool[0] = tSwCamNum;
					tUI_CuSetting.tAdoSrcCamNum = tSwCamNum;
					UI_SwitchCameraSource();
					break;
				}
			}
		}
	}
#endif
}
//------------------------------------------------------------------------------
void UI_UpdateAppStatus(void *ptAppStsReport)
{
	APP_StatusReport_t *pAppStsRpt = (APP_StatusReport_t *)ptAppStsReport;

	switch(pAppStsRpt->tAPP_ReportType)
	{
		case APP_PAIRSTS_RPT:
		{
			UI_Result_t tPair_Result  = (UI_Result_t)pAppStsRpt->ubAPP_Report[0];
			UI_CamNum_t tAppAdoSrcNum = (UI_CamNum_t)pAppStsRpt->ubAPP_Report[1];
			uint8_t ubAppPairFlag	  = pAppStsRpt->ubAPP_Report[2];
			void (*UI_RptPairFunc[])(UI_Result_t) =
			{
				UI_ReportPairingResult,
				UI_ReportAppPairingResult,
			};

			if(TRUE == ubAppPairFlag)
			{
				tPairInfo.tPairSelCam   = (UI_CamNum_t)pAppStsRpt->ubAPP_Report[3];
				tPairInfo.tDispLocation = (UI_DisplayLocation_t)pAppStsRpt->ubAPP_Report[4];
			}
			UI_RptPairFunc[ubAppPairFlag](tPair_Result);
			if((rUI_SUCCESS == tPair_Result) &&
			   (tUI_CuSetting.tAdoSrcCamNum != tAppAdoSrcNum))
				pAppStsRpt->ubAPP_Report[1] = tUI_CuSetting.tAdoSrcCamNum;
			break;
		}
		case APP_LINKSTS_RPT:
			UI_ReportCamConnectionStatus(pAppStsRpt->ubAPP_Report);
			break;
		case APP_VWMODESTS_RPT:
            ubUI_DispChangeFlag = 0;
			if(pAppStsRpt->ubAPP_Report[0] != SCAN_VIEW)
				UI_DisableScanMode();
			break;
		case APP_VOXMODESTS_RPT:
			ubUI_StopUpdateStsBarFlag = pAppStsRpt->ubAPP_Report[0];
			if(TRUE == ubUI_StopUpdateStsBarFlag)
				break;
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			UI_ClearStatusBarOsdIcon();
			UI_ClearCamConnectStatusFlag();
			UI_RemoveLostLinkLogo();
			break;
		case APP_PAIRUDCAM_PRT:
		{
			UI_CamNum_t tDelCam 	= (UI_CamNum_t)pAppStsRpt->ubAPP_Report[0];
			uint8_t ubAppRrefUiFlag = pAppStsRpt->ubAPP_Report[1];

			if(TRUE == ubAppRrefUiFlag)
			{
				tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
				UI_ClearStatusBarOsdIcon();
				UI_ClearCamConnectStatusFlag();
			}
			UI_ChkPreviewCamSrc4UnBind(tDelCam);
			UI_UnBindCam(tDelCam);
			break;
		}
		case APP_DISPPAIRICON_RPT:
		{
			UI_DisplayAppPairingScreen();
			return;
		}
		case APP_TRXBWSWRET_RPT:
		{
			UI_Result_t tUI_TrxBwSwRet;

			tUI_TrxBwSwRet = (rSUCCESS == pAppStsRpt->ubAPP_Report[0])?rUI_SUCCESS:rUI_FAIL;
			if(rUI_SUCCESS == tUI_TrxBwSwRet)
			{
				UI_CamsBwMode_t tBwMode;

				tBwMode = (UI_CamsBwMode_t)pAppStsRpt->ubAPP_Report[1];
				UI_SwitchViewTypeByTrxBwMode(tBwMode);
			}
			else
				printd(DBG_ErrorLvl, "  Switch BW Mode Fail !\n");
			if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) &&
			   (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode))
			{
				osDelay(100);
				UI_VideoRecordingExec(UI_REC_START);
			}
			break;
		}
		default:
			break;
	}
	if(pAppStsRpt->tAPP_State == APP_LINK_STATE)
	{
		if(tUI_SyncAppState != pAppStsRpt->tAPP_State)
			UI_RemoveLostLinkLogo();
		ubUI_ResetPeriodFlag = TRUE;
		if((SCAN_VIEW == tCamViewSel.tCamViewType) && (FALSE == ubUI_ScanStartFlag) &&
		   (UI_RECPLAYLIST_STATE != tUI_State) && (UI_PHOTOPLAYLIST_STATE != tUI_State) && (UI_PHOTOPLAYNRDY_STATE != tUI_State))
			UI_EnableScanMode();
	}
	if(FALSE == ubUI_CuStartUpFlag)
	{
		ADO_SetDacR2RVol(tUI_VOLTable[tUI_CuSetting.VolLvL.tVOL_UpdateLvL]);
//		if(PS_VOX_MODE == tUI_CuSetting.tPsMode)
//			UI_EnableVox();
		if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode))
			UI_VideoRecordingExec(UI_REC_START);
		ubUI_CuStartUpFlag = TRUE;
	}
	osSemaphoreWait(osUI_CuSemId, osWaitForever);
	tUI_CuSetting.IconSts.ubClearThdCntFlag = (tUI_SyncAppState == pAppStsRpt->tAPP_State)?FALSE:TRUE;
	tUI_SyncAppState = pAppStsRpt->tAPP_State;
	osSemaphoreRelease(osUI_CuSemId);
}
//------------------------------------------------------------------------------
void UI_UpdateStatus(uint16_t *pThreadCnt)
{
	APP_EventMsg_t tUI_GetLinkStsMsg = {0};
	uint8_t ubUI_SendMsg2AppFlag = FALSE;

	osSemaphoreWait(osUI_CuSemId, osWaitForever);
	UI_CLEAR_THREADCNT(tUI_CuSetting.IconSts.ubClearThdCntFlag, *pThreadCnt);
	switch(tUI_SyncAppState)
	{
		case APP_IDLE_STATE:
			ubUI_SendMsg2AppFlag = TRUE;
			break;
		case APP_LOSTLINK_STATE:
			ubUI_SendMsg2AppFlag = TRUE;
			if(FALSE == tUI_CuSetting.IconSts.ubShowLostLogoFlag)
			{
				UI_ShowLostLinkLogo(pThreadCnt);
				(*pThreadCnt)++;
				goto END_UPDATESTS;
			}
			break;
		case APP_LINK_STATE:
			ubUI_SendMsg2AppFlag = TRUE;
			if(tUI_State == UI_DISPLAY_STATE)
			{
				UI_RedrawStatusBar(pThreadCnt);
				(*pThreadCnt)++;
				goto END_UPDATESTS;
			}
			break;
		case APP_PAIRING_STATE:
			UI_DrawPairingStatusIcon();
			osSemaphoreRelease(osUI_CuSemId);
			return;
		default:
			break;
	}
	*pThreadCnt 	    					= 0;
	tUI_CuSetting.IconSts.ubDrawStsIconFlag = (UI_SHOWSTSICON_STATE == tUI_State)?tUI_CuSetting.IconSts.ubDrawStsIconFlag:FALSE;
END_UPDATESTS:
	UI_UpdateBriLvlIcon();
	UI_UpdateVolLvlIcon();
	UI_UpdateRecStsIcon();
	UI_UpdateWarningNoteIcon();
	tUI_CuSetting.IconSts.ubRdPairIconFlag 	= FALSE;
	osSemaphoreRelease(osUI_CuSemId);
	if(ubUI_SendMsg2AppFlag == TRUE)
	{
		tUI_GetLinkStsMsg.ubAPP_Event 		= APP_LINKSTATUS_REPORT_EVENT;
		UI_SendMessageToAPP(&tUI_GetLinkStsMsg);
	}	
}
//------------------------------------------------------------------------------
void UI_EventHandles(UI_Event_t *ptEventPtr)
{
	if(FALSE == ubUI_CuStartUpFlag)
		return;
	switch(ptEventPtr->tEventType)
	{
		case AKEY_EVENT:
		case PKEY_EVENT:
			osSemaphoreWait(osUI_CuSemId, osWaitForever);
			UI_KeyEventExec(ptEventPtr->pvEvent);
			osSemaphoreRelease(osUI_CuSemId);
			break;
		case SCANMODE_EVENT:
			UI_ScanModeExec();
			break;
		case FWUPG_EVENT:
			KNL_SDUpgradeFwFunc();
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
APP_EventMsg_t *tUI_ViewTypeSetup(UI_CamViewType_t tViewType)
{
	static APP_EventMsg_t tUI_ViewTypeParam = {0};
	UI_CamNum_t tCamNum;

	tCamViewSel.tCamViewType = tViewType;
	if((DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum) ||
	   ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum) && (DUAL_VIEW == tViewType)))
		return NULL;
	switch(tViewType)
	{
		case SINGLE_VIEW:
		case DUAL_VIEW:
			tCamViewSel.tCamViewPool[0] = NO_CAM;
			tCamViewSel.tCamViewPool[1] = NO_CAM;
			for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
			{
				if(tUI_CamStatus[tCamNum].ulCAM_ID != INVALID_ID)
				{
					if(NO_CAM == tCamViewSel.tCamViewPool[0])
					{
						tCamViewSel.tCamViewPool[0] = tCamNum;
					}
					else if(NO_CAM == tCamViewSel.tCamViewPool[1])
					{
						tCamViewSel.tCamViewPool[1] = tCamNum;
						break;
					}
				}
			}
			if(NO_CAM == tCamViewSel.tCamViewPool[0])
				return NULL;
			if(NO_CAM == tCamViewSel.tCamViewPool[1])
				tCamViewSel.tCamViewPool[1] = ((tCamViewSel.tCamViewPool[0] + 1) >= ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?CAM_2T:CAM_4T))?CAM1:
											   ((UI_CamNum_t)(tCamViewSel.tCamViewPool[0] + 1));
			tUI_ViewTypeParam.ubAPP_Message[0] = tCamViewSel.tCamViewPool[0];
			tUI_ViewTypeParam.ubAPP_Message[1] = tCamViewSel.tCamViewPool[1];
			break;
		case QUAD_VIEW:
			for(tCamNum = CAM1; tCamNum <= CAM4; tCamNum++)
			{
				tCamViewSel.tCamViewPool[tCamNum] = tCamNum;
				tUI_ViewTypeParam.ubAPP_Message[tCamNum] = tCamViewSel.tCamViewPool[tCamNum];
			}
			break;
		case V3_2T1B_VIEW:
			for(tCamNum = CAM1; tCamNum <= (CAM4-1); tCamNum++)
			{
				tCamViewSel.tCamViewPool[tCamNum] = tCamNum;
				tUI_ViewTypeParam.ubAPP_Message[tCamNum] = tCamViewSel.tCamViewPool[tCamNum];
			}
			break;
		default:
			return NULL;
	}
	tUI_CuSetting.tAdoSrcCamNum = tCamViewSel.tCamViewPool[0];

	return &tUI_ViewTypeParam;
}
//------------------------------------------------------------------------------
void UI_ClearOsdImage(void)
{
	OSD_IMG_INFO tOsdImgInfo;

	tOsdImgInfo.uwHSize  = uwOSD_GetHSize();
	tOsdImgInfo.uwVSize  = uwOSD_GetVSize();
	tOsdImgInfo.uwXStart = 0;
	tOsdImgInfo.uwYStart = 0;
	OSD_EraserImg1(&tOsdImgInfo);
}
//------------------------------------------------------------------------------
void UI_PowerKey(void)
{
	BUZ_PlayPowerOffSound();
	osDelay(600);			//wait buzzer play finish
	LCDBL_ENABLE(UI_DISABLE);
	POWER_LED_IO  = 0;
	SIGNAL_LED_IO(0);
	RTC_WriteUserRam(RTC_RECORD_PWRSTS_ADDR, RTC_PWRSTS_KEEP_TAG);
	RTC_SetGPO_1(0, RTC_PullDownEnable);
	if(UI_REC_START == tUI_RecPlayAct.tRecAct)
		UI_VideoRecordingExec(UI_REC_STOP);
	printd(DBG_Debug1Lvl, "Power OFF!\n");
	RTC_PowerDisable();
	while(1);
}
//------------------------------------------------------------------------------
void UI_MenuKey(void)
{
	switch(tUI_State)
	{
		case UI_DISPLAY_STATE:
			tUI_State = UI_MAINMENU_STATE;
			tUI_MenuItem.ubItemPreIdx = CAMERAS_ITEM;
			tUI_MenuItem.ubItemIdx 	  = CAMERAS_ITEM;
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			UI_ClearStatusBarOsdIcon();
			UI_DrawMenuPage();
			break;
		case UI_MAINMENU_STATE:
		{
			UI_ClearOsdImage();
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
			if(FALSE == tUI_CuSetting.IconSts.ubShowLostLogoFlag)
				UI_DrawCUStatusIcon();
			tUI_State = UI_DISPLAY_STATE;
			break;
		}
		case UI_SUBMENU_STATE:
		{
			tUI_State = UI_MAINMENU_STATE;
			UI_ResetSubMenuInfo();
			if(TRUE == ubUI_FastStateFlag)
			{
				ubUI_FastStateFlag = FALSE;
				UI_ClearCamConnectStatusFlag();
				UI_ClearOsdImage();
				tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
				tUI_State = UI_DISPLAY_STATE;
				break;
			}
			ubUI_RecSubMenuFlag = FALSE;
			UI_DrawMenuPage();
			break;
		}
		case UI_SUBSUBSUBMENU_STATE:
		case UI_CAM_SEL_STATE:
		case UI_SET_VDOMODE_STATE:
		case UI_SET_ADOSRC_STATE:
		case UI_SET_CUPSMODE_STATE:
		case UI_SET_CAMECOMODE_STATE:
		case UI_ENGMODE_STATE:
		case UI_CAMSETTINGMENU_STATE:
		case UI_SET_CAMCOLOR_STATE:
		case UI_DPTZ_CONTROL_STATE:
		case UI_MD_WINDOW_STATE:
		case UI_4TVIEWSEL_STATE:
		case UI_DUALVIEW_CAMSEL_STATE:
		case UI_SDFWUPG_STATE:
		case UI_RECFILES_SEL_STATE:
		case UI_RECFOLDER_SEL_STATE:
		case UI_RECPLAYLIST_STATE:
		case UI_RECPLAYADOSRC_SEL_STATE:
		case UI_RECPLAYDISPTYPE_SEL_STATE:
		case UI_PHOTOPLAYLIST_STATE:
		case UI_SDCARDFMT_STATE:
			if(tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr)
				tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr(EXIT_ARROW);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_UpArrowKey(void)
{
	switch(tUI_State)
	{
		case UI_DISPLAY_STATE:
		case UI_MAINMENU_STATE:
		case UI_SUBMENU_STATE:
		case UI_SUBSUBMENU_STATE:
		case UI_SUBSUBSUBMENU_STATE:
		case UI_SET_CAMCOLOR_STATE:
		case UI_DPTZ_CONTROL_STATE:
		case UI_MD_WINDOW_STATE:
		case UI_DUALVIEW_CAMSEL_STATE:
		case UI_SET_ADOSRC_STATE:
		case UI_RECFILES_SEL_STATE:
		case UI_RECFOLDER_SEL_STATE:
		case UI_ENGMODE_STATE:
		case UI_SPRF_SEL_STATE:
			if(tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr)
				tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr(UP_ARROW);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_DownArrowKey(void)
{
	switch(tUI_State)
	{
		case UI_DISPLAY_STATE:
		case UI_MAINMENU_STATE:
		case UI_SUBMENU_STATE:
		case UI_SUBSUBMENU_STATE:
		case UI_SUBSUBSUBMENU_STATE:
		case UI_CAM_SEL_STATE:
		case UI_SET_ADOSRC_STATE:
		case UI_SET_CAMCOLOR_STATE:
		case UI_DPTZ_CONTROL_STATE:
		case UI_MD_WINDOW_STATE:
		case UI_4TVIEWSEL_STATE:
		case UI_DUALVIEW_CAMSEL_STATE:
		case UI_RECFILES_SEL_STATE:
		case UI_RECFOLDER_SEL_STATE:
		case UI_ENGMODE_STATE:
		case UI_SPRF_SEL_STATE:
			if(tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr)
				tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr(DOWN_ARROW);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_LeftArrowKey(void)
{
	switch(tUI_State)
	{
		case UI_DISPLAY_STATE:
		case UI_MAINMENU_STATE:
		case UI_SUBMENU_STATE:
		case UI_SUBSUBMENU_STATE:
		case UI_SUBSUBSUBMENU_STATE:
		case UI_CAM_SEL_STATE:
		case UI_SET_VDOMODE_STATE:
		case UI_SET_ADOSRC_STATE:
		case UI_SET_CUPSMODE_STATE:
		case UI_SET_CAMECOMODE_STATE:
		case UI_CAMSETTINGMENU_STATE:
		case UI_SET_CAMCOLOR_STATE:
		case UI_DPTZ_CONTROL_STATE:
		case UI_MD_WINDOW_STATE:
		case UI_SDFWUPG_STATE:
		case UI_RECFOLDER_SEL_STATE:
		case UI_RECFILES_SEL_STATE:
		case UI_RECPLAYLIST_STATE:
		case UI_RECPLAYADOSRC_SEL_STATE:
		case UI_RECPLAYDISPTYPE_SEL_STATE:
		case UI_SDCARDFMT_STATE:
			if(tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr)
				tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr(LEFT_ARROW);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_RightArrowKey(void)
{
	switch(tUI_State)
	{
		case UI_DISPLAY_STATE:
		case UI_MAINMENU_STATE:
		case UI_SUBMENU_STATE:
		case UI_SUBSUBMENU_STATE:
		case UI_SUBSUBSUBMENU_STATE:
		case UI_CAM_SEL_STATE:
		case UI_SET_VDOMODE_STATE:
		case UI_SET_ADOSRC_STATE:
		case UI_SET_CUPSMODE_STATE:
		case UI_SET_CAMECOMODE_STATE:
		case UI_CAMSETTINGMENU_STATE:
		case UI_SET_CAMCOLOR_STATE:
		case UI_DPTZ_CONTROL_STATE:
		case UI_MD_WINDOW_STATE:
		case UI_SDFWUPG_STATE:
		case UI_RECFILES_SEL_STATE:
		case UI_RECFOLDER_SEL_STATE:
		case UI_RECPLAYLIST_STATE:
		case UI_RECPLAYADOSRC_SEL_STATE:
		case UI_RECPLAYDISPTYPE_SEL_STATE:
		case UI_SDCARDFMT_STATE:
		case UI_SPRF_SEL_STATE:
			if(tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr)
				tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr(RIGHT_ARROW);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_EnterKey(void)
{
	switch(tUI_State)
	{
		case UI_DISPLAY_STATE:
		case UI_MAINMENU_STATE:
		case UI_SUBMENU_STATE:
		case UI_SUBSUBMENU_STATE:
		case UI_SUBSUBSUBMENU_STATE:
		case UI_CAM_SEL_STATE:
		case UI_SET_VDOMODE_STATE:
		case UI_SET_ADOSRC_STATE:
		case UI_SET_CUPSMODE_STATE:
		case UI_SET_CAMECOMODE_STATE:
		case UI_CAMSETTINGMENU_STATE:
		case UI_DPTZ_CONTROL_STATE:
		case UI_MD_WINDOW_STATE:
		case UI_4TVIEWSEL_STATE:
		case UI_DUALVIEW_CAMSEL_STATE:
		case UI_SDFWUPG_STATE:
		case UI_RECFILES_SEL_STATE:
		case UI_RECFOLDER_SEL_STATE:
		case UI_RECPLAYLIST_STATE:
		case UI_RECPLAYADOSRC_SEL_STATE:
		case UI_RECPLAYDISPTYPE_SEL_STATE:
		case UI_SDCARDFMT_STATE:
		case UI_ENGMODE_STATE:
		case UI_PAIRING_STATE:
		case UI_SPRF_SEL_STATE:
			if(tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr)
				tUI_StateMap2MenuFunc[tUI_State].pvFuncPtr(ENTER_ARROW);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_ShowColorSettingValue(uint8_t ubValue)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint8_t ubUnits = 0, ubTens = 0, ubHunds = 0;

	ubHunds = ubValue / 100;
	ubTens  = (ubValue - (ubHunds * 100)) / 10;
	ubUnits = ubValue - (ubHunds * 100 + ubTens * 10);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORVALUEMASK_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	if(ubHunds)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ENGNUM0_ICON+ubHunds, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart = 547;
		tOsdImgInfo.uwYStart = 530;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ENGNUM0_ICON+ubTens, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart = 572;
		tOsdImgInfo.uwYStart = 530;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ENGNUM0_ICON+ubUnits, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart = 597;
		tOsdImgInfo.uwYStart = 530;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
	else if(ubTens)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ENGNUM0_ICON+ubTens, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart = 562;
		tOsdImgInfo.uwYStart = 530;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ENGNUM0_ICON+ubUnits, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart = 582;
		tOsdImgInfo.uwYStart = 530;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
	else
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ENGNUM0_ICON+ubUnits, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart = 572;
		tOsdImgInfo.uwYStart = 530;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
}
//------------------------------------------------------------------------------
void UI_CameraSettingMenu1Key(void)
{
	if(UI_DISPLAY_STATE != tUI_State)
	{
		UI_MenuKey();
		return;
	}
#ifdef RTC676x
	if(DISPLAY_1T1R != tUI_CuSetting.ubTotalCamNum)
#else
	if((DISPLAY_1T1R != tUI_CuSetting.ubTotalCamNum) && (APP_LINK_STATE == tUI_SyncAppState))
#endif
	{
		UI_CameraSelectionKey();
		return;
	}
#if APP_FS_FILE_LIST_STYLE
	KNL_ThmShowInfo.ubInFldListFlg = 1;
#endif
	UI_DrawDCIMFolderMenu();
}
//------------------------------------------------------------------------------
void UI_DrawColorSettingMenu(void)
{
	OSD_IMG_INFO tOsdImgInfo;

	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSET_BG, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORRGB_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORBL_ITEM, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSETUPNOR_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSETDNNOR_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	UI_ShowColorSettingValue(tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamColorParam.ubColorBL);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORRIGHT_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
	tUI_State = UI_SET_CAMCOLOR_STATE;
}
//------------------------------------------------------------------------------
void UI_CameraSettingMenu2Key(void)
{
	if((APP_LOSTLINK_STATE == tUI_SyncAppState) ||
	   (SINGLE_VIEW != tCamViewSel.tCamViewType) ||
	   (UI_DISPLAY_STATE != tUI_State))
		return;

	UI_DrawColorSettingMenu();
}
//------------------------------------------------------------------------------
void UI_DrawMDSettingScreen(void)
{
}
//------------------------------------------------------------------------------
void UI_DrawCameraSettingMenu(UI_CameraSettingMenu_t tCamSetMenu)
{
	switch(tCamSetMenu)
	{
		case UI_CAMISP_SETUP:
			tUI_State = UI_SUBMENU_STATE;
			OSD_Weight(OSD_WEIGHT_7DIV8);
			tUI_MenuItem.ubItemIdx = CAMERAS_ITEM;
			UI_DrawSubMenuPage(CAMERAS_ITEM);
			ubUI_FastStateFlag = TRUE;
			break;
		case UI_CAMFUNC_SETUP:
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_CameraSettingMenu(UI_ArrowKey_t tArrowKey)
{
}
//------------------------------------------------------------------------------
void UI_CameraColorSetting(UI_ArrowKey_t tArrowKey)
{
	static uint8_t ubUI_ColorSetItem = UI_IMGBL_SETTING;
	OSD_IMG_INFO tOsdImgInfo;
	UI_CUReqCmd_t tCamSetColorCmd;
	uint8_t *pUI_ColorParm[4] = {(uint8_t *)&tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamColorParam.ubColorBL,
								 (uint8_t *)&tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamColorParam.ubColorContrast,
								 (uint8_t *)&tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamColorParam.ubColorSaturation,
								 (uint8_t *)&tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamColorParam.ubColorHue};

	tCamSetColorCmd.tDS_CamNum 				= tCamViewSel.tCamViewPool[0];
	tCamSetColorCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
	tCamSetColorCmd.ubCmd[UI_SETTING_ITEM]  = UI_IMGPROC_SETTING;
	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(UI_IMGBL_SETTING == ubUI_ColorSetItem)
				return;
			if(UI_IMGHUE_SETTING == ubUI_ColorSetItem)
			{
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORRIGHTMASK_ICON, 1, &tOsdImgInfo);
				tOsdImgInfo.uwXStart = 0;
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORRIGHT_ICON, 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			}
			--ubUI_ColorSetItem;
			break;
		case RIGHT_ARROW:
			if(UI_IMGHUE_SETTING == ubUI_ColorSetItem)
				return;
			if(++ubUI_ColorSetItem == UI_IMGHUE_SETTING)
			{
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORRIGHTMASK_ICON, 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORLEFT_ICON, 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			}
			break;
		case DOWN_ARROW:
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSETDNHL_ICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			if(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING] > 0)
			{
				tCamSetColorCmd.ubCmd[UI_SETTING_DATA]   = ubUI_ColorSetItem;
				tCamSetColorCmd.ubCmd[UI_SETTING_DATA+1] = --(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
				tCamSetColorCmd.ubCmd_Len				 = 4;
				if(UI_SendRequestToCAM(osThreadGetId(), &tCamSetColorCmd) == rUI_SUCCESS)
				{
					UI_ShowColorSettingValue(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
					UI_UpdateDevStatusInfo();
				}
				else
					++(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
			}
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSETDNNOR_ICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			return;
		case UP_ARROW:
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSETUPHL_ICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			if(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING] < 127)
			{
				tCamSetColorCmd.ubCmd[UI_SETTING_DATA]   = ubUI_ColorSetItem;
				tCamSetColorCmd.ubCmd[UI_SETTING_DATA+1] = ++(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
				tCamSetColorCmd.ubCmd_Len				 = 4;
				if(UI_SendRequestToCAM(osThreadGetId(), &tCamSetColorCmd) == rUI_SUCCESS)
				{
					UI_ShowColorSettingValue(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
					UI_UpdateDevStatusInfo();
				}
				else
					--(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
			}
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_COLORSETUPNOR_ICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			return;
		case EXIT_ARROW:
			//UI_ClearCamConnectStatusFlag();
			tOsdImgInfo.uwXStart = 0;
			tOsdImgInfo.uwYStart = 0;
			tOsdImgInfo.uwHSize  = uwOSD_GetHSize();
			tOsdImgInfo.uwVSize  = 100;
			OSD_EraserImg2(&tOsdImgInfo);
			ubUI_ColorSetItem = UI_IMGBL_SETTING;
			tUI_State = UI_DISPLAY_STATE;
			return;
		default:
			return;
	}
	UI_ShowColorSettingValue(*pUI_ColorParm[ubUI_ColorSetItem-UI_IMGBL_SETTING]);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_COLORBL_ITEM + (ubUI_ColorSetItem - UI_IMGBL_SETTING)), 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
UI_Result_t UI_DPTZ_KeyPress(uint8_t ubKeyID, uint8_t ubKeyMapIdx)
{
	return rUI_FAIL;
}
//------------------------------------------------------------------------------
void UI_DPTZ_KeyRelease(uint8_t ubKeyID)
{
}
//------------------------------------------------------------------------------
void UI_DPTZ_Control(UI_ArrowKey_t tArrowKey)
{
}
//------------------------------------------------------------------------------
void UI_MD_Window(UI_ArrowKey_t tArrowKey)
{
}
//------------------------------------------------------------------------------
void UI_CameraSelectionKey(void)
{
	OSD_IMG_INFO tOsdImgInfo[(OSD2IMG_SELCAM2TDISABLE_ICON-OSD2IMG_SELCAM1ONLINE_ICON)+1] = {0};
	uint16_t uwDisplayImgIdx = 0, uwStartIdx;
	uint16_t uwXOffset  = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?200:0;
	uint8_t ubSelItem;
	UI_CamNum_t tCamNum;
	static uint8_t ubUI_UpdateCamSelFlag = FALSE;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAM1ONLINE_ICON, ((OSD2IMG_SELCAM2TDISABLE_ICON-OSD2IMG_SELCAM1ONLINE_ICON)+1), &tOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	if(FALSE == ubUI_UpdateCamSelFlag)
	{
		tUI_CamNumSel = (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)?(UI_CamNum_t)((VDO_DISP_TYPE == KNL_DISP_H)?H_TYPE_ITEM:QUAD_TYPE_ITEM):(UI_CamNum_t)tUI_CuSetting.ubTotalCamNum;
		ubUI_UpdateCamSelFlag = TRUE;
	}
	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
	#ifdef RTC676x
		uwDisplayImgIdx = (((tCamNum == CAM4)?(tCamNum+1):tCamNum)*2) +
		                  ((tUI_CamStatus[tCamNum].ulCAM_ID == INVALID_ID)?1:0);
	#else
		uwDisplayImgIdx = (((tCamNum == CAM4)?(tCamNum+1):tCamNum)*2) +
		                  (((tUI_CamStatus[tCamNum].ulCAM_ID == INVALID_ID) || (tUI_CamStatus[tCamNum].tCamConnSts == CAM_OFFLINE))?1:0);
	#endif
		tOsdImgInfo[uwDisplayImgIdx].uwXStart += uwXOffset;
		tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
	}
	if(DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)
	{
		OSD_IMG_INFO tOsdImg4TInfo[4];

		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SEL4TDUALONLINE_ICON, 4, &tOsdImg4TInfo[0]);
		uwStartIdx = (VDO_DISP_TYPE == KNL_DISP_H)?
		             (tCamViewSel.tCamViewType == QUAD_VIEW)?OSD2IMG_SELCAM4TENABLE_ICON:OSD2IMG_SELCAM4T_H_ENABLE_ICON:OSD2IMG_SELCAM4TENABLE_ICON;
		uwDisplayImgIdx = (uwStartIdx - OSD2IMG_SELCAM1ONLINE_ICON);
		tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
		tOSD_Img2(&tOsdImg4TInfo[((tUI_CuSetting.ubPairedCamNum >= 1)?0:1)], OSD_QUEUE);
		tOSD_Img2(&tOsdImg4TInfo[((tUI_CuSetting.ubPairedCamNum > 1)?2:3)], OSD_QUEUE);
		ubSelItem = (tCamViewSel.tCamViewType == H_VIEW)?H_TYPE_ITEM:
					(tCamViewSel.tCamViewType == QUAD_VIEW)?QUAD_TYPE_ITEM:
		            (tCamViewSel.tCamViewType == DUAL_VIEW)?DUAL_TYPE_ITEM:
					(tCamViewSel.tCamViewType == SCAN_VIEW)?SCAN_TYPE_ITEM:tCamViewSel.tCamViewPool[0];
		tUI_CamNumSel = (UI_CamNum_t)ubSelItem;
	}
	else if(DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)
	{
		uwStartIdx = OSD2IMG_SELCAM2TENABLE_ICON;
		uwDisplayImgIdx = (uwStartIdx - OSD2IMG_SELCAM1ONLINE_ICON);
		tOsdImgInfo[uwDisplayImgIdx].uwXStart += 21;
		tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
		ubSelItem = (tCamViewSel.tCamViewType == DUAL_VIEW)?CAM_2T:tCamViewSel.tCamViewPool[0];
		tUI_CamNumSel = (UI_CamNum_t)ubSelItem;
	}
	else
	{
		ubSelItem = tCamViewSel.tCamViewPool[0];
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo[0]);
	tOsdImgInfo[0].uwXStart += ((ubSelItem * 92) + uwXOffset);
	tOSD_Img2(&tOsdImgInfo[0], OSD_UPDATE);
	tUI_State = UI_CAM_SEL_STATE;
	if(UI_REC_START == tUI_RecPlayAct.tRecAct)
	{
		OSD_IMG_INFO tRecOsdImgInfo[3];

		osDelay(20);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_RECORDINGNACT_ICON, 3, &tRecOsdImgInfo);
		tOSD_Img2(&tRecOsdImgInfo[1], OSD_QUEUE);
		tOSD_Img2(&tRecOsdImgInfo[2], OSD_UPDATE);
	}
}
//------------------------------------------------------------------------------
UI_Result_t UI_SwitchViewType(UI_CamViewType_t tViewType)
{
	UI_Result_t tUI_ChkResult = rUI_SUCCESS;
	UI_CamNum_t tNextCamNum;

	if(DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)
	{
		tCamViewSel.tCamViewPool[0] = (tUI_CamNumSel == CAM_2T)?(DISP_LEFT == tUI_CamStatus[CAM1].tCamDispLocation)?CAM1:CAM2:tUI_CamNumSel;
		tCamViewSel.tCamViewPool[1] = ((tCamViewSel.tCamViewPool[0] + 1) > CAM2)?CAM1:CAM2;
	}
	else if((DUAL_TYPE_ITEM == tUI_CamNumSel) && (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (CAMS_2T_BWMODE == tUI_CuSetting.tCamsBwMode))
	{
		UI_SwitchViewTypeByTrxBwMode(tUI_CuSetting.tCamsBwMode);
		return tUI_ChkResult;
	}
	else if(SCAN_VIEW != tViewType)
	{
		tCamViewSel.tCamViewPool[0] = (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)?(tUI_CamNumSel == DUAL_TYPE_ITEM)?tCamViewSel.tCamViewPool[0]:tUI_CamNumSel:CAM1;
		tNextCamNum = ((tUI_CamNumSel + 1) > CAM4)?CAM1:(UI_CamNum_t)(tUI_CamNumSel + 1);
		tCamViewSel.tCamViewPool[1] = (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)?(tUI_CamNumSel == DUAL_TYPE_ITEM)?tCamViewSel.tCamViewPool[1]:tNextCamNum:tNextCamNum;
	}
	if((DUAL_TYPE_ITEM == tUI_CamNumSel) &&
	   (CAMS_4T_BWMODE == tUI_CuSetting.tCamsBwMode) && (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum))
	{
		UI_CameraSelection4DualView(ENTER_ARROW);
		return tUI_ChkResult;
	}
	ubUI_DualViewExFlag = FALSE;
	if(SCAN_VIEW == tViewType)
	{
		tUI_ChkResult = UI_CheckCameraSource4SV();
	#if (VDO_DATAPATH_MODE == VDO_PATH_ONLY_LIVECAM)
		if(rUI_SUCCESS == tUI_ChkResult)
		{
			if(UI_PHOTOCAP_MODE != tUI_CuSetting.tVdoMode)
			{
				tUI_CuSetting.RecInfo.tREC_Mode = REC_OFF;
				tUI_CuSetting.tVdoMode = UI_PHOTOCAP_MODE;
				UI_UpdateDevStatusInfo();
			}
		}
	#endif
	}
	if(rUI_SUCCESS == tUI_ChkResult)
	{
		tCamViewSel.tCamViewType = tViewType;
		UI_SwitchCameraSource();
	}
	return tUI_ChkResult;
}
//------------------------------------------------------------------------------
void UI_Camera4tViewSelection(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	static UI_CamViewType_t tUI_Cam4TViewTypeSel;
	static uint8_t ubUI_4TCamSelFlag = FALSE;
	uint16_t uwOsd4tImgIdx;

	if(FALSE == ubUI_4TCamSelFlag)
	{
		tUI_Cam4TViewTypeSel = (QUAD_VIEW == tCamViewSel.tCamViewType)?QUAD_VIEW:H_VIEW;
		ubUI_4TCamSelFlag = TRUE;
	}
	switch(tArrowKey)
	{
		case DOWN_ARROW:
			tUI_Cam4TViewTypeSel = (H_VIEW == tUI_Cam4TViewTypeSel)?QUAD_VIEW:H_VIEW;
			uwOsd4tImgIdx 		 = (H_VIEW == tUI_Cam4TViewTypeSel)?OSD2IMG_CAM4THVIEWSEL_ICON:OSD2IMG_CAM4TQUADVIEWSEL_ICON;
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwOsd4tImgIdx, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			break;
		case ENTER_ARROW:
			UI_CameraSelection(EXIT_ARROW);
		case EXIT_ARROW:
			tOsdImgInfo.uwXStart  = 662;
			tOsdImgInfo.uwYStart  = 48;
			tOsdImgInfo.uwHSize   = 200;
			tOsdImgInfo.uwVSize   = 62;
			OSD_EraserImg2(&tOsdImgInfo);
			ubUI_4TCamSelFlag = FALSE;
			if(ENTER_ARROW == tArrowKey)
			{
				UI_SwitchViewType(tUI_Cam4TViewTypeSel);
				tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
				UI_ClearStatusBarOsdIcon();
				break;
			}
			uwOsd4tImgIdx = (H_VIEW == tCamViewSel.tCamViewType)?OSD2IMG_SELCAM4T_H_ENABLE_ICON:OSD2IMG_SELCAM4TENABLE_ICON;
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwOsd4tImgIdx, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart += (((H_VIEW == tCamViewSel.tCamViewType)?H_TYPE_ITEM:QUAD_TYPE_ITEM) * 92);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			tUI_State = UI_CAM_SEL_STATE;
			break;
		default:
			return;
	}
}
//------------------------------------------------------------------------------
void UI_CameraSelection(UI_ArrowKey_t tArrowKey)
{
	UI_CamNum_t tPreCamNum = tUI_CamNumSel;
	OSD_IMG_INFO tOsdImgInfo;	
	UI_CamViewType_t tCamViewTypeSel;
	UI_Result_t tUI_ChkResult;
	uint16_t uwXOffset  = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?200:0;
	uint8_t ubWarnNoteShowFlag = FALSE;

	if(DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum)
		return;

	tPreCamNum = tUI_CamNumSel;
	switch(tArrowKey)
	{
		case LEFT_ARROW:
		case RIGHT_ARROW:
			tUI_CamNumSel = UI_ChangeSelectCamNum4UiMenu(&tPreCamNum, &tArrowKey);
			if(tUI_CamNumSel == NO_CAM)
			{
				tUI_CamNumSel = tPreCamNum;
				break;
			}
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMNOR_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart += ((tPreCamNum * 92) + uwXOffset);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart += ((tUI_CamNumSel * 92) + uwXOffset);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			break;
		case DOWN_ARROW:
		#if (APP_ADO_FUNC_ENABLE == 1)
#if APP_FS_FILE_LIST_STYLE
			KNL_ThmShowInfo.ubInFldListFlg = 1;
#endif
			if((SINGLE_VIEW == tCamViewSel.tCamViewType) || (SCAN_VIEW == tCamViewSel.tCamViewType))
			{
				UI_DrawDCIMFolderMenu();
			}
			else
			{
				tOsdImgInfo.uwXStart  = 177;
				tOsdImgInfo.uwYStart  = 100;
				tOsdImgInfo.uwHSize   = 690;
				tOsdImgInfo.uwVSize   = 180;
				OSD_EraserImg2(&tOsdImgInfo);
				UI_ChangeAudioSourceKey();
			}
		#else
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			UI_ClearStatusBarOsdIcon();
			UI_DrawDCIMFolderMenu();
		#endif
			break;
		case ENTER_ARROW:
		#if (VDO_DATAPATH_MODE == VDO_PATH_ONLY_LIVECAM)
			if(UI_REC_START == tUI_RecPlayAct.tRecAct)
			{
				ubWarnNoteShowFlag = TRUE;
			}
			else
		#endif
			{
				tCamViewTypeSel = (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)?((tUI_CamNumSel == H_TYPE_ITEM) && (VDO_DISP_TYPE == KNL_DISP_H))?H_VIEW:
																			    ( tUI_CamNumSel == QUAD_TYPE_ITEM)?QUAD_VIEW:
																				( tUI_CamNumSel == DUAL_TYPE_ITEM)?DUAL_VIEW:
																				( tUI_CamNumSel == SCAN_TYPE_ITEM)?SCAN_VIEW:SINGLE_VIEW:
								  (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?( tUI_CamNumSel == CAM_2T)?DUAL_VIEW:SINGLE_VIEW:SINGLE_VIEW;
				if((CAMS_4T_BWMODE != tUI_CuSetting.tCamsBwMode) &&
				   ((H_VIEW == tCamViewTypeSel) || (QUAD_VIEW == tCamViewTypeSel)))
					break;
				if((CAMS_2T_BWMODE != tUI_CuSetting.tCamsBwMode) && (CAMS_4T_BWMODE != tUI_CuSetting.tCamsBwMode) &&
				   ((DUAL_VIEW == tCamViewTypeSel) || (SCAN_VIEW == tCamViewTypeSel)))
					break;
				if((SCAN_TYPE_ITEM == tUI_CamNumSel) && (SCAN_VIEW == tCamViewSel.tCamViewType))
					goto EXIT_CAMSELECT_MENU;
				if(SCAN_VIEW == tCamViewSel.tCamViewType)
					UI_DisableScanMode();
				if((UI_CAM_SEL_STATE == tUI_State) &&
				   ((H_VIEW == tCamViewTypeSel) || (QUAD_VIEW == tCamViewTypeSel)))
				{
					OSD_IMG_INFO tOsd4TImgInfo[4];

					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAM4THVIEWSEL_ICON, 4, &tOsd4TImgInfo);
					tOSD_Img2(&tOsd4TImgInfo[((QUAD_VIEW == tCamViewSel.tCamViewType)?1:0)], OSD_QUEUE);
					tOSD_Img2(&tOsd4TImgInfo[2], OSD_QUEUE);
					tOSD_Img2(&tOsd4TImgInfo[3], OSD_UPDATE);
					tUI_State = UI_4TVIEWSEL_STATE;
					break;
				}
				tUI_ChkResult = UI_SwitchViewType(tCamViewTypeSel);
				if((DISPLAY_2T1R != tUI_CuSetting.ubTotalCamNum) &&
				   (CAMS_2T_BWMODE != tUI_CuSetting.tCamsBwMode) && (DUAL_VIEW == tCamViewTypeSel))
					break;
			}
		case EXIT_ARROW:
EXIT_CAMSELECT_MENU:
			tOsdImgInfo.uwXStart  = 177;
			tOsdImgInfo.uwYStart  = 100;
			tOsdImgInfo.uwHSize   = 690;
			tOsdImgInfo.uwVSize   = 180;
			if(ENTER_ARROW == tArrowKey)
			{
				if(TRUE == ubWarnNoteShowFlag)
				{
					OSD_EraserImg2(&tOsdImgInfo);
					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_RECORDINGWARN_ICON, 1, &tOsdImgInfo);
					osDelay(80);
					tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
					tUI_CuSetting.WarnIcon.tWarnNote 	   = UI_WARN_RECMODE;
					tUI_CuSetting.WarnIcon.ubWarnUpdateCnt = UI_WARNINGNOTE_PERIOD;
					tUI_State = UI_SHOWSTSICON_STATE;
					ubWarnNoteShowFlag = FALSE;
					break;
				}
				else if(rUI_SUCCESS == tUI_ChkResult)
				{
					tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
					UI_ClearStatusBarOsdIcon();
				}
			}
			UI_ClearCamConnectStatusFlag();
			OSD_EraserImg2(&tOsdImgInfo);
			tUI_State = UI_DISPLAY_STATE;
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_CameraSelection4DualView(UI_ArrowKey_t tArrowKey)
{
	static UI_DualViewCamSel_t tCamSelIdx = DUAL_CAM1_CAM2;
	OSD_IMG_INFO tDualSelOsdImgInfo[8];
	UI_Result_t tUI_ChkResult = rUI_SUCCESS;
	uint16_t uwUI_DualCamSelIdx = 0;
	uint8_t ubUI_CamSelTable[DUAL_VIEWCAMSEL_MAX] = {[DUAL_CAM1_CAM2] = 0x1,
													 [DUAL_CAM1_CAM3] = 0x2,
													 [DUAL_CAM1_CAM4] = 0x3,
													 [DUAL_CAM2_CAM1] = 0x10,
													 [DUAL_CAM2_CAM3] = 0x12,
													 [DUAL_CAM2_CAM4] = 0x13,
													 [DUAL_CAM3_CAM1] = 0x20,
													 [DUAL_CAM3_CAM2] = 0x21,
													 [DUAL_CAM3_CAM4] = 0x23,
													 [DUAL_CAM4_CAM1] = 0x30,
													 [DUAL_CAM4_CAM2] = 0x31,
													 [DUAL_CAM4_CAM3] = 0x32};	
	if(UI_DUALVIEW_CAMSEL_STATE != tUI_State)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DUALVIEWSELWIN, 8, &tDualSelOsdImgInfo[0]);
		tOSD_Img2(&tDualSelOsdImgInfo[0], OSD_QUEUE);
		uwUI_DualCamSelIdx = (TRUE == ubUI_DualViewExFlag)?((ubUI_CamSelTable[tCamSelIdx] >> 4) + 1):1;
		tOSD_Img2(&tDualSelOsdImgInfo[uwUI_DualCamSelIdx], OSD_QUEUE);
		uwUI_DualCamSelIdx = (TRUE == ubUI_DualViewExFlag)?((ubUI_CamSelTable[tCamSelIdx] & 0xF) + 1):2;
		tDualSelOsdImgInfo[uwUI_DualCamSelIdx].uwXStart += 40;
		tOSD_Img2(&tDualSelOsdImgInfo[uwUI_DualCamSelIdx], OSD_QUEUE);
		tCamSelIdx = (TRUE == ubUI_DualViewExFlag)?tCamSelIdx:DUAL_CAM1_CAM2;
		tOSD_Img2(&tDualSelOsdImgInfo[6], OSD_QUEUE);
		tOSD_Img2(&tDualSelOsdImgInfo[7], OSD_UPDATE);
		tUI_State = UI_DUALVIEW_CAMSEL_STATE;
		return;
	}
	switch(tArrowKey)
	{
		case UP_ARROW:
			if(DUAL_CAM1_CAM2 == tCamSelIdx)
				return;
			--tCamSelIdx;
			break;
		case DOWN_ARROW:
			if(DUAL_CAM4_CAM3 == tCamSelIdx)
				return;
			++tCamSelIdx;
			break;
		case ENTER_ARROW:
			tUI_ChkResult = ((tCamViewSel.tCamViewPool[0] == (UI_CamNum_t)(ubUI_CamSelTable[tCamSelIdx] >> 4)) &&
							 (tCamViewSel.tCamViewPool[1] == (UI_CamNum_t)(ubUI_CamSelTable[tCamSelIdx] & 0xF)) &&
		                     (DUAL_VIEW == tCamViewSel.tCamViewType))?rUI_FAIL:rUI_SUCCESS;
			tCamViewSel.tCamViewType = DUAL_VIEW;
			if(rUI_SUCCESS == tUI_ChkResult)
			{
				tCamViewSel.tCamViewPool[0] = (UI_CamNum_t)(ubUI_CamSelTable[tCamSelIdx] >> 4);
				tCamViewSel.tCamViewPool[1] = (UI_CamNum_t)(ubUI_CamSelTable[tCamSelIdx] & 0xF);
				UI_SwitchCameraSource();
				ubUI_DualViewExFlag = TRUE;
			}
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			UI_ClearStatusBarOsdIcon();
			UI_ClearCamConnectStatusFlag();
			tDualSelOsdImgInfo[0].uwXStart	= 469;
			tDualSelOsdImgInfo[0].uwYStart	= 45;
			tDualSelOsdImgInfo[0].uwHSize	= 200;
			tDualSelOsdImgInfo[0].uwVSize	= 60;
			OSD_EraserImg2(&tDualSelOsdImgInfo[0]);
			tUI_State = UI_DISPLAY_STATE;
			return;
		case EXIT_ARROW:
			tDualSelOsdImgInfo[0].uwXStart	= 469;
			tDualSelOsdImgInfo[0].uwYStart	= 45;
			tDualSelOsdImgInfo[0].uwHSize	= 200;
			tDualSelOsdImgInfo[0].uwVSize	= 60;
			OSD_EraserImg2(&tDualSelOsdImgInfo[0]);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DUALVIEWSELDELWIN, 1, &tDualSelOsdImgInfo[0]);
			tOSD_Img2(&tDualSelOsdImgInfo[0], OSD_UPDATE);
			tUI_State = UI_CAM_SEL_STATE;
			return;
		default:
			break;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DUALVIEWSELCAM1, 4, &tDualSelOsdImgInfo[0]);
	uwUI_DualCamSelIdx = (ubUI_CamSelTable[tCamSelIdx] >> 4);
	tOSD_Img2(&tDualSelOsdImgInfo[uwUI_DualCamSelIdx], OSD_QUEUE);
	uwUI_DualCamSelIdx = (ubUI_CamSelTable[tCamSelIdx] & 0xF);
	tDualSelOsdImgInfo[uwUI_DualCamSelIdx].uwXStart += 40;
	tOSD_Img2(&tDualSelOsdImgInfo[uwUI_DualCamSelIdx], OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_ChangeAudioSourceKey(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwDisp2TImgIdx[4] = {OSD2IMG_SELADOCAM1ONLINE_ICON,   OSD2IMG_SELADOCAM1ONLINE_ICON,
								  OSD2IMG_SELADOCAM2_1ONLINE_ICON, OSD2IMG_SELADOCAM2_1OFFLINE_ICON};
	uint16_t uwDisp4TImgIdx[8] = {OSD2IMG_SELADOCAM1ONLINE_ICON, OSD2IMG_SELADOCAM1OFFLINE_ICON,
								  OSD2IMG_SELADOCAM2ONLINE_ICON, OSD2IMG_SELADOCAM2OFFLINE_ICON,
								  OSD2IMG_SELADOCAM3ONLINE_ICON, OSD2IMG_SELADOCAM3OFFLINE_ICON,
								  OSD2IMG_SELADOCAM4ONLINE_ICON, OSD2IMG_SELADOCAM4OFFLINE_ICON};
	uint16_t uwDisplayImgIdx;
	uint16_t uwXOffset = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?110:0;
	uint16_t uwXItemOffset = 142;
	UI_CamNum_t tCamNum;

	if((APP_LOSTLINK_STATE == tUI_SyncAppState) || (tUI_State != UI_CAM_SEL_STATE) ||
	   (DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum))
		return;

	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		uwDisplayImgIdx  = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?uwDisp2TImgIdx[tCamNum*2]:uwDisp4TImgIdx[tCamNum*2];
		uwDisplayImgIdx += (((tUI_CamStatus[tCamNum].ulCAM_ID == INVALID_ID) || (tUI_CamStatus[tCamNum].tCamConnSts == CAM_OFFLINE))?1:0);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, uwDisplayImgIdx, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart += uwXOffset;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart += ((tUI_CuSetting.tAdoSrcCamNum*93) + uwXOffset + uwXItemOffset);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
	tUI_State = UI_SET_ADOSRC_STATE;
}
//------------------------------------------------------------------------------
void UI_ChangeAudioSource(UI_ArrowKey_t tArrowKey)
{
	static UI_CamNum_t tAdoCamNumSel;
	static uint8_t ubUI_UpdateAdoCamSelFlag = FALSE;
	UI_CamNum_t tPreAdoCamNum = tAdoCamNumSel;
	uint16_t uwXOffset = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?110:0;
	uint16_t uwXItemOffset = 142;
	uint8_t ubCamNum;
	OSD_IMG_INFO tOsdImgInfo;

	if(FALSE == ubUI_UpdateAdoCamSelFlag)
	{
		tAdoCamNumSel = tUI_CuSetting.tAdoSrcCamNum;
		ubUI_UpdateAdoCamSelFlag = TRUE;
	}
	tPreAdoCamNum = tAdoCamNumSel;
	switch(tArrowKey)
	{
		case UP_ARROW:
			UI_CameraSelectionKey();
			return;
		case DOWN_ARROW:
			if(SINGLE_VIEW != tCamViewSel.tCamViewType)
				UI_DrawDCIMFolderMenu();	//!UI_DrawCameraSettingMenu(UI_CAMISP_SETUP);
			ubUI_UpdateAdoCamSelFlag = FALSE;
			return;
		case LEFT_ARROW:
			if(tAdoCamNumSel == CAM1)
				return;
			for(ubCamNum = tAdoCamNumSel; ubCamNum > CAM1; ubCamNum--)
			{
				if((tUI_CamStatus[ubCamNum - 1].ulCAM_ID != INVALID_ID) &&
				   (tUI_CamStatus[ubCamNum - 1].tCamConnSts == CAM_ONLINE))
				{
					tAdoCamNumSel = (UI_CamNum_t)(ubCamNum - 1);
					break;
				}
				if((ubCamNum - 1) == CAM1)
					return;
			}
			break;
		case RIGHT_ARROW:
			if((tAdoCamNumSel + 1) >= tUI_CuSetting.ubTotalCamNum)
				return;
			for(ubCamNum = (tAdoCamNumSel + 1); ubCamNum < tUI_CuSetting.ubTotalCamNum; ubCamNum++)
			{
				if((tUI_CamStatus[ubCamNum].ulCAM_ID != INVALID_ID) &&
				   (tUI_CamStatus[ubCamNum].tCamConnSts == CAM_ONLINE))
				{
					tAdoCamNumSel = (UI_CamNum_t)ubCamNum;
					break;
				}
			}
			if(ubCamNum == tUI_CuSetting.ubTotalCamNum)
				return;
			break;
		case ENTER_ARROW:
			UI_SwitchAudioSource(tAdoCamNumSel);
			UI_UpdateDevStatusInfo();
		case EXIT_ARROW:
			if(ENTER_ARROW == tArrowKey)
				UI_ClearStatusBarOsdIcon();
			UI_ClearCamConnectStatusFlag();
			tOsdImgInfo.uwXStart  = 223;
			tOsdImgInfo.uwYStart  = 100;
			tOsdImgInfo.uwHSize   = 590;
			tOsdImgInfo.uwVSize   = 180;
			OSD_EraserImg2(&tOsdImgInfo);
			ubUI_UpdateAdoCamSelFlag = FALSE;
			tUI_State = UI_DISPLAY_STATE;
			return;
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMNOR_ICON, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart += ((tPreAdoCamNum*93) + uwXOffset + uwXItemOffset);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart += ((tAdoCamNumSel*93) + uwXOffset + uwXItemOffset);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
#define UI_MENUICON_NUM		5
#define UI_WRICON_OFFSET	2
//------------------------------------------------------------------------------
void UI_ChangeVideoMode(UI_ArrowKey_t tArrowKey)
{
	static UI_VdoModeList_t tUI_VdoModeSet = UI_VDOPHOTO_MODE;
	static UI_VdoModeList_t tVdoModeSel = UI_VDOPHOTO_MODE;
	static uint8_t ubUI_UpdateVdoModeFlag = FALSE;
	UI_VdoModeList_t tPreVdoMode = UI_VDOPHOTO_MODE;
	uint16_t uwVdoModeOsdImg[UI_VDOMODELIST_MAX] = {OSD2IMG_RECLOOPMODENOR_ICON, OSD2IMG_RECMANUMODENOR_ICON,
												    OSD2IMG_RECTRIGMODENOR_ICON, OSD2IMG_PHOTOSHOOTMODENOR_ICON};
	OSD_IMG_INFO tOsdImgInfo;

	if(FALSE == ubUI_UpdateVdoModeFlag)
	{
		tUI_VdoModeSet = tVdoModeSel = tPreVdoMode = (UI_PHOTOCAP_MODE == tUI_CuSetting.tVdoMode)?UI_VDOPHOTO_MODE:
												     (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode)?UI_VDORECLOOP_MODE:
												     (REC_MANUAL  == tUI_CuSetting.RecInfo.tREC_Mode)?UI_VDORECMANU_MODE:UI_VDORECTRIG_MODE;
		ubUI_UpdateVdoModeFlag = TRUE;
	}
	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(tVdoModeSel == UI_VDORECLOOP_MODE)
				return;
			tPreVdoMode = tVdoModeSel;
			tVdoModeSel--;
			break;
		case RIGHT_ARROW:
			if(tVdoModeSel == UI_VDOPHOTO_MODE)
				return;
			tPreVdoMode = tVdoModeSel;
			tVdoModeSel++;
			break;
		case ENTER_ARROW:
			if(tVdoModeSel == UI_VDORECTRIG_MODE)
				return;
		#if (VDO_DATAPATH_MODE == VDO_PATH_ONLY_LIVECAM)
			if((tUI_VdoModeSet != tVdoModeSel) &&
			   ((UI_VDOPHOTO_MODE == tVdoModeSel) || (SCAN_VIEW != tCamViewSel.tCamViewType)))
		#else
			if(tUI_VdoModeSet != tVdoModeSel)
		#endif
			{
			#if (!APP_SD_FUNC_ENABLE || !APP_REC_FUNC_ENABLE)
				if((UI_VDORECLOOP_MODE == tVdoModeSel) || (UI_VDORECMANU_MODE == tVdoModeSel))
					return;
			#endif
			#if !APP_PHOTOGRAPH_FUNC_ENABLE
				if(UI_VDOPHOTO_MODE == tVdoModeSel)
					return;
			#endif
				if(UI_RECORDING_MODE == tUI_CuSetting.tVdoMode)
				{
					ubUI_VdoRecChkFlag = ((UI_REC_STOP == tUI_RecPlayAct.tRecAct) && (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode))?FALSE:TRUE;
					UI_VideoRecordingExec(UI_REC_STOP);
				}
				tUI_CuSetting.RecInfo.tREC_Mode = (UI_VDORECLOOP_MODE == tVdoModeSel)?REC_LOOPING:
												  (UI_VDORECMANU_MODE == tVdoModeSel)?REC_MANUAL:
												  (UI_VDORECTRIG_MODE == tVdoModeSel)?REC_TRIGGER:REC_OFF;
				tUI_CuSetting.tVdoMode = (REC_OFF == tUI_CuSetting.RecInfo.tREC_Mode)?UI_PHOTOCAP_MODE:UI_RECORDING_MODE;
				if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode))
					UI_VideoRecordingExec(UI_REC_START);
                else
                    KNL_SetRecordFunc(KNL_RECORDFUNC_DISABLE);
				tUI_VdoModeSet = tVdoModeSel;
				UI_UpdateDevStatusInfo();
			}
		case EXIT_ARROW:
			if(UI_SDCARDFMT_STATE != tUI_State)
			{
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_RECLOOPMODEHL_ICON, 1, &tOsdImgInfo);
				tOsdImgInfo.uwHSize = 515;
				tOsdImgInfo.uwVSize = 80;
				OSD_EraserImg2(&tOsdImgInfo);
			}
			tUI_State = (UI_SET_VDOMODE_STATE == tUI_State)?UI_DISPLAY_STATE:tUI_State;
			ubUI_UpdateVdoModeFlag = FALSE;
			UI_ClearCamConnectStatusFlag();
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			return;
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (uwVdoModeOsdImg[tPreVdoMode]+UI_ICON_HIGHLIGHT), 1, &tOsdImgInfo);
	OSD_EraserImg2(&tOsdImgInfo);
	UI_DrawHLandNormalIcon(uwVdoModeOsdImg[tPreVdoMode], (uwVdoModeOsdImg[tVdoModeSel]+UI_ICON_HIGHLIGHT));
}
//------------------------------------------------------------------------------
void UI_CuPowerSaveKey(void)
{
//	OSD_IMG_INFO tOsdImgInfo[4];

//	if((APP_LOSTLINK_STATE == tUI_SyncAppState)	||
// 	   (tUI_State != UI_DISPLAY_STATE) ||
//	   (PS_VOX_MODE == tUI_CuSetting.tPsMode))
//		return;

//	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_VOXOPT_ICON, 4, &tOsdImgInfo[0]) != OSD_OK)
//	{
//		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
//		return;
//	}
//	tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
//	tOSD_Img2(&tOsdImgInfo[1], OSD_QUEUE);
//	tOSD_Img2(&tOsdImgInfo[3], OSD_UPDATE);
//	tUI_State = UI_SET_CUPSMODE_STATE;
}
//------------------------------------------------------------------------------
UI_Result_t UI_SetupPuVoxMode(void)
{
	UI_CUReqCmd_t tPsCmd;
	UI_CamNum_t tCamNum;
	UI_Result_t tVoxRet = rUI_FAIL, tBuNotifyRet = rUI_SUCCESS;

	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		if(PS_ECO_MODE == tUI_CamStatus[tCamNum].tCamPsMode)
			continue;
		if(CAM_OFFLINE == tUI_CamStatus[tCamNum].tCamConnSts)
			continue;
		tPsCmd.tDS_CamNum 				= tCamNum;
		tPsCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
		tPsCmd.ubCmd[UI_SETTING_ITEM]   = UI_VOXMODE_SETTING;
		tPsCmd.ubCmd[UI_SETTING_DATA]   = PS_VOX_MODE;
		tPsCmd.ubCmd_Len  				= 3;
		tBuNotifyRet = UI_SendRequestToCAM(osThreadGetId(), &tPsCmd);
		if(rUI_SUCCESS == tBuNotifyRet)
			tVoxRet = rUI_SUCCESS;
		else
			printd(DBG_ErrorLvl, "CAM%d:VOX Notify Fail !\n", (tCamNum + 1));
		tUI_CamStatus[tCamNum].tCamPsMode = PS_VOX_MODE;
	}
	if(rUI_SUCCESS == tVoxRet)
		UI_EnableVox();
	return tVoxRet;
}
//------------------------------------------------------------------------------
UI_Result_t UI_SetupPuAdoOnlyMode(void)
{
	APP_EventMsg_t tUI_PsMessage = {0};

	LCDBL_ENABLE(UI_DISABLE);
	UI_DisableScanMode();
	tUI_PsMessage.ubAPP_Event 	   = APP_POWERSAVE_EVENT;
	tUI_PsMessage.ubAPP_Message[0] = 2;		//! Message Length
	tUI_PsMessage.ubAPP_Message[1] = PS_ADOONLY_MODE;
	tUI_PsMessage.ubAPP_Message[2] = TRUE;
	UI_SendMessageToAPP(&tUI_PsMessage);
	tUI_CuSetting.tPsMode = PS_ADOONLY_MODE;
	UI_EnableScanMode();

	return rUI_SUCCESS;
}
//------------------------------------------------------------------------------
UI_Result_t UI_SetupPuWorMode(void)
{
	UI_CUReqCmd_t tPsCmd;
	UI_CamNum_t tCamNum;
	UI_Result_t tWorRet = rUI_FAIL, tBuNotifyRet = rUI_SUCCESS;

	tPsCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
	tPsCmd.ubCmd[UI_SETTING_ITEM]   = UI_WORMODE_SETTING;
	tPsCmd.ubCmd[UI_SETTING_DATA]   = PS_WOR_MODE;
	tPsCmd.ubCmd_Len  				= 3;
	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		if(CAM_OFFLINE == tUI_CamStatus[tCamNum].tCamConnSts)
			continue;
		tPsCmd.tDS_CamNum = tCamNum;
		tBuNotifyRet = UI_SendRequestToCAM(osThreadGetId(), &tPsCmd);
		if(rUI_SUCCESS == tBuNotifyRet)
			tWorRet = rUI_SUCCESS;
		else
			printd(DBG_ErrorLvl, "CAM%d:WOR Setting Fail !\n", (tCamNum + 1));
	}
	if(rUI_SUCCESS == tWorRet)
	{
		APP_EventMsg_t tUI_PsMessage = {0};

		tUI_CuSetting.tPsMode = PS_WOR_MODE;
		UI_UpdateDevStatusInfo();
		tUI_PsMessage.ubAPP_Event 	    = APP_POWERSAVE_EVENT;
		tUI_PsMessage.ubAPP_Message[0]  = 3;		//! Message Length
		tUI_PsMessage.ubAPP_Message[1]  = PS_WOR_MODE;
		tUI_PsMessage.ubAPP_Message[2]  = FALSE;
		tUI_PsMessage.ubAPP_Message[3]  = CAM1;
		UI_SendMessageToAPP(&tUI_PsMessage);
	}
	return rUI_SUCCESS;
}
//------------------------------------------------------------------------------
UI_Result_t UI_SetupCamEcoMode(UI_CamNum_t tECO_CamNum)
{
	APP_EventMsg_t tUI_PsMessage = {0};

	tUI_PsMessage.ubAPP_Event 	    = APP_POWERSAVE_EVENT;
	tUI_PsMessage.ubAPP_Message[0]  = 4;		//! Message Length
	tUI_PsMessage.ubAPP_Message[1]  = PS_ECO_MODE;
	if((POWER_NORMAL_MODE == tUI_CamStatus[tECO_CamNum].tCamPsMode) &&
	   (FALSE == ulUI_MonitorPsFlag[tECO_CamNum]))
	{
		UI_CUReqCmd_t tPsCmd;

		tPsCmd.tDS_CamNum 				= tECO_CamNum;
		tPsCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
		tPsCmd.ubCmd[UI_SETTING_ITEM]   = UI_ECOMODE_SETTING;
		tPsCmd.ubCmd[UI_SETTING_DATA]   = PS_ECO_MODE;
		tPsCmd.ubCmd_Len  				= 3;
		if(tUI_CamStatus[tECO_CamNum].tCamConnSts == CAM_ONLINE)
		{
			UI_SendRequestToCAM(NULL, &tPsCmd);
			tUI_CamStatus[tECO_CamNum].tCamPsMode = PS_ECO_MODE;
			UI_UpdateDevStatusInfo();
			tUI_PsMessage.ubAPP_Message[2]  = FALSE;
			tUI_PsMessage.ubAPP_Message[3]  = tECO_CamNum;
			tUI_PsMessage.ubAPP_Message[4]  = FALSE;
			UI_SendMessageToAPP(&tUI_PsMessage);
		}
	}
	else if(PS_ECO_MODE == tUI_CamStatus[tECO_CamNum].tCamPsMode)
	{
		tUI_PsMessage.ubAPP_Message[2]  = TRUE;
		tUI_PsMessage.ubAPP_Message[3]  = tECO_CamNum;
		tUI_PsMessage.ubAPP_Message[4]  = TRUE;
		UI_SendMessageToAPP(&tUI_PsMessage);
	}
	
	return rUI_SUCCESS;
}
//------------------------------------------------------------------------------
void UI_CamPowerSaveKey(void)
{
//	OSD_IMG_INFO tOsdImgInfo;
//	uint16_t uwDisp2TImgIdx[4] = {OSD2IMG_SELECOCAM1ONLINE_ICON,   OSD2IMG_SELECOCAM1ONLINE_ICON,
//								  OSD2IMG_SELECOCAM2_1ONLINE_ICON, OSD2IMG_SELECOCAM2_1OFFLINE_ICON};
//	uint16_t uwDisp4TImgIdx[8] = {OSD2IMG_SELECOCAM1ONLINE_ICON, OSD2IMG_SELECOCAM1OFFLINE_ICON,
//								  OSD2IMG_SELECOCAM2ONLINE_ICON, OSD2IMG_SELECOCAM2OFFLINE_ICON,
//								  OSD2IMG_SELECOCAM3ONLINE_ICON, OSD2IMG_SELECOCAM3OFFLINE_ICON,
//								  OSD2IMG_SELECOCAM4ONLINE_ICON, OSD2IMG_SELECOCAM4OFFLINE_ICON};
//	uint16_t uwDisplayImgIdx;
//	uint16_t uwXOffset = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?150:0;
//	uint16_t uwXItemOffset = 142, uwXEcoOffset = 142;	
//	UI_CamNum_t tCamNum;

//	if(PS_VOX_MODE == tUI_CuSetting.tPsMode)
//	{
//		UI_DisableVox();
//		return;
//	}
//	if(PS_ADOONLY_MODE == tUI_CuSetting.tPsMode)
//	{
//		UI_DisableCuAdoOnlyMode();
//		return;
//	}

//	if((UI_DISPLAY_STATE != tUI_State) ||
//	   (TRUE == tUI_CuSetting.IconSts.ubShowLostLogoFlag))
//		return;

//	if((DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum) ||
//	   (SINGLE_VIEW == tCamViewSel.tCamViewType))
//	{
//		UI_SetupCamEcoMode(tCamViewSel.tCamViewPool[0]);
//		return;
//	}
//	tUI_CamEcoCamNum = NO_CAM;
//	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
//	{
//		uwXEcoOffset     = 0;
//		uwDisplayImgIdx  = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?uwDisp2TImgIdx[tCamNum*2]:uwDisp4TImgIdx[tCamNum*2];
//		if((tUI_CamStatus[tCamNum].ulCAM_ID == INVALID_ID) ||
//		   ((tUI_CamStatus[tCamNum].tCamConnSts == CAM_OFFLINE) && (PS_ECO_MODE != tUI_CamStatus[tCamNum].tCamPsMode)))
//		{
//			uwDisplayImgIdx = ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum) && (CAM2 == tCamNum))?OSD2IMG_SELCAM2_1OFFLINE_ICON:(uwDisplayImgIdx+1);
//		}
//		else
//		{
//			if(PS_ECO_MODE == tUI_CamStatus[tCamNum].tCamPsMode)
//			{
//				uwDisplayImgIdx = ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum) && (CAM2 == tCamNum))?OSD2IMG_SELCAM2_1ONLINE_ICON:(uwDisplayImgIdx-37);
//				uwXEcoOffset    = ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum) && (CAM2 == tCamNum))?0:97;
//			}
//			tUI_CamEcoCamNum = (NO_CAM == tUI_CamEcoCamNum)?tCamNum:tUI_CamEcoCamNum;
//		}
//		tOSD_GetOsdImgInfor(1, OSD_IMG2, uwDisplayImgIdx, 1, &tOsdImgInfo);	
//		tOsdImgInfo.uwXStart += (uwXOffset + uwXEcoOffset);
//		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
//	}
//	if(NO_CAM != tUI_CamEcoCamNum)
//	{
//		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
//		tOsdImgInfo.uwXStart += ((tUI_CamEcoCamNum*93) + uwXOffset + uwXItemOffset);
//		tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
//	}
//	tUI_State = UI_SET_CAMECOMODE_STATE;
}
//------------------------------------------------------------------------------
void UI_CuPowerSaveModeSelection(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	static UI_PowerSaveMode_t tUI_PsMode = PS_VOX_MODE;
//	UI_PowerSaveMode_t tUI_PrePsMode = PS_WOR_MODE;

	switch(tArrowKey)
	{
//		case LEFT_ARROW:
//			if(PS_VOX_MODE == tUI_PsMode)
//				return;
//			tUI_PrePsMode = tUI_PsMode;
//			tUI_PsMode = PS_VOX_MODE;
//			break;
//		case RIGHT_ARROW:
//			if(PS_WOR_MODE == tUI_PsMode)
//				return;
//			tUI_PrePsMode = tUI_PsMode;
//			tUI_PsMode = PS_WOR_MODE;
//			break;
//		case ENTER_ARROW:
//			if(PS_VOX_MODE == tUI_PsMode)
//			{
//				tUI_PsMode = (rUI_SUCCESS != UI_SetupPuVoxMode())?POWER_NORMAL_MODE:tUI_PsMode;
//			}
//			else if(PS_WOR_MODE == tUI_PsMode)
//			{
//				UI_SetupPuWorMode();
//			}
		case EXIT_ARROW:
			UI_ClearCamConnectStatusFlag();
			tOsdImgInfo.uwXStart = 340;
			tOsdImgInfo.uwYStart = 110;
			tOsdImgInfo.uwHSize  = 325;
			tOsdImgInfo.uwVSize  = 170;
			OSD_EraserImg2(&tOsdImgInfo);
			tUI_State = (ENTER_ARROW == tArrowKey)?(PS_VOX_MODE == tUI_PsMode)?UI_VOXPS_STATE:UI_DISPLAY_STATE:UI_DISPLAY_STATE;
			tUI_PsMode = PS_VOX_MODE;
			return;
		default:
			return;
	}
//	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PSSELECTNOR_ICON, 1, &tOsdImgInfo);
//	tOsdImgInfo.uwXStart += (PS_WOR_MODE == tUI_PrePsMode)?156:0;
//	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
//	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PSSELECTHL_ICON, 1, &tOsdImgInfo);
//	tOsdImgInfo.uwXStart += (PS_WOR_MODE == tUI_PsMode)?156:0;
//	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_CamPowerSaveModeSelection(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
//	UI_CamNum_t tEcoPrevCamNum = tUI_CamEcoCamNum;
//	uint16_t uwXOffset = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?150:0;
//	uint16_t uwXItemOffset = 142;

	switch(tArrowKey)
	{
//		case LEFT_ARROW:
//		case RIGHT_ARROW:
//			tUI_CamEcoCamNum = UI_ChangeSelectCamNum4UiMenu(&tEcoPrevCamNum, &tArrowKey);
//			if(tUI_CamEcoCamNum >= tUI_CuSetting.ubTotalCamNum)
//			{
//				tUI_CamEcoCamNum = tEcoPrevCamNum;
//				return;
//			}
//			break;
//		case ENTER_ARROW:
//			if(UI_SetupCamEcoMode(tUI_CamEcoCamNum) == rUI_FAIL)
//				return;
		case EXIT_ARROW:
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			if(DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)
				UI_ClearCamConnectStatusFlag();
			tOsdImgInfo.uwXStart  = 223;
			tOsdImgInfo.uwYStart  = 100;
			tOsdImgInfo.uwHSize   = 590;
			tOsdImgInfo.uwVSize   = 180;
			OSD_EraserImg2(&tOsdImgInfo);
			if(ENTER_ARROW == tArrowKey)
				osDelay(800);
			tUI_State = UI_DISPLAY_STATE;
			return;
		default:
			return;
	}
//	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMNOR_ICON, 1, &tOsdImgInfo);
//	tOsdImgInfo.uwXStart += ((tEcoPrevCamNum*93) + uwXOffset + uwXItemOffset);
//	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
//	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
//	tOsdImgInfo.uwXStart += ((tUI_CamEcoCamNum*93) + uwXOffset + uwXItemOffset);
//	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_UpdatePushTalkIcon(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwLcd_HSize  = uwOSD_GetHSize();
	uint16_t uwLcd_VSize  = uwOSD_GetVSize();
	uint16_t uwXOffset[11] = {[DISP_UPPER_LEFT] = 457,             			[DISP_UPPER_RIGHT] 	= (457 + (uwLcd_HSize/2)),
	                          [DISP_LOWER_LEFT] = 457, 			   			[DISP_LOWER_RIGHT] 	= (457 + (uwLcd_HSize/2)),
							  [DISP_LEFT] 	    = 442,			   			[DISP_RIGHT] 	  	= 954,
							  [DISP_H_L] 	    = 201, 			   			[DISP_H_R] 		  	= (201 + UI_HVIEW_ICON_XOFFSET),
							  [DISP_H_CU] 	    = 713, 		       			[DISP_H_CL] 		= 713};
	uint16_t uwYOffset[11] = {[DISP_UPPER_LEFT] = 210,             			[DISP_UPPER_RIGHT] 	= 210,
	                          [DISP_LOWER_LEFT] = (210 + (uwLcd_VSize/2)), 	[DISP_LOWER_RIGHT] 	= (210 + (uwLcd_VSize/2)),
							  [DISP_LEFT] 	    = 510, 		       			[DISP_RIGHT] 	  	= 510,
							  [DISP_H_L] 	    = 510,  		   			[DISP_H_R] 		  	= 510,
							  [DISP_H_CU] 	    = 210, 		      			[DISP_H_CL] 		= (210 + (uwLcd_VSize/2))};
	UI_DisplayLocation_t tUI_DispLoc, t4TQuadDefuLoc[CAM_4T] = {DISP_UPPER_LEFT, DISP_UPPER_RIGHT, DISP_LOWER_LEFT, DISP_LOWER_RIGHT};

	tUI_DispLoc = ((tCamViewSel.tCamViewType == SINGLE_VIEW) || (tCamViewSel.tCamViewType == SCAN_VIEW))?DISP_LOWER_RIGHT:
				   ((VDO_DISP_TYPE == KNL_DISP_H) && (QUAD_VIEW == tCamViewSel.tCamViewType))?t4TQuadDefuLoc[tUI_CuSetting.tAdoSrcCamNum]:tUI_CamStatus[tUI_CuSetting.tAdoSrcCamNum].tCamDispLocation;
	if(tCamViewSel.tCamViewType == DUAL_VIEW)
	{
		if((tUI_CuSetting.tAdoSrcCamNum != tCamViewSel.tCamViewPool[0]) && (tUI_CuSetting.tAdoSrcCamNum != tCamViewSel.tCamViewPool[1]))
			return;
		tUI_DispLoc = (tUI_CuSetting.tAdoSrcCamNum == tCamViewSel.tCamViewPool[0])?DISP_LEFT:DISP_RIGHT;
	}
	if(OSD_OK != tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PTTMIC_ICON, 1, &tOsdImgInfo))
		return;
	tOsdImgInfo.uwXStart += uwXOffset[tUI_DispLoc];
	tOsdImgInfo.uwYStart += uwYOffset[tUI_DispLoc];
	switch(ubUI_PttStartFlag)
	{
		case TRUE:
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			break;
		case FALSE:
			OSD_EraserImg2(&tOsdImgInfo);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PushTalkKey(void)
{
#if (APP_ADO_FUNC_ENABLE == 1)
	APP_EventMsg_t tUI_PttMessage = {0};

	if(APP_LOSTLINK_STATE == tUI_SyncAppState)
		return;
	if((tCamViewSel.tCamViewType == DUAL_VIEW) &&
	   ((tUI_CuSetting.tAdoSrcCamNum != tCamViewSel.tCamViewPool[0]) && (tUI_CuSetting.tAdoSrcCamNum != tCamViewSel.tCamViewPool[1])))
		return;
	tUI_PttMessage.ubAPP_Event 	 	= APP_PTT_EVENT;
	tUI_PttMessage.ubAPP_Message[0] = 1;		//! Message Length
	tUI_PttMessage.ubAPP_Message[1] = ubUI_PttStartFlag;
	UI_SendMessageToAPP(&tUI_PttMessage);
	SPEAKER_EN(((TRUE == ubUI_PttStartFlag)?UI_DISABLE:UI_ENABLE));
	if(UI_DISPLAY_STATE == tUI_State)
		UI_UpdatePushTalkIcon();
#endif
}
//------------------------------------------------------------------------------
void UI_DisplayArrowKeyFunc(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwOsdImgIdx = 0;

	if(LCD_JPEG_ENABLE == tLCD_GetJpegDecoderStatus())
		return;

	switch(tArrowKey)
	{
		case LEFT_ARROW:
		{
			tUI_CuSetting.VolLvL.ubVOL_UpdateCnt = UI_UPDATEVOLLVL_PERIOD;
			if(tUI_CuSetting.VolLvL.tVOL_UpdateLvL == VOL_LVL0)
			{
				uwOsdImgIdx = OSD2IMG_VOLUME_LVL0_ICON;
				break;
			}
			uwOsdImgIdx = OSD2IMG_VOLUME_LVL0_ICON+(--tUI_CuSetting.VolLvL.tVOL_UpdateLvL);
			if(tUI_CuSetting.VolLvL.tVOL_UpdateLvL == VOL_LVL0)
			{
				ADO_SetDacMute(DAC_MR_0p5DB_1SAMPLE, ADO_ON);
				break;
			}
            ADO_SetDacR2RVol(tUI_VOLTable[tUI_CuSetting.VolLvL.tVOL_UpdateLvL]);
			break;
		}
		case RIGHT_ARROW:
		{
			tUI_CuSetting.VolLvL.ubVOL_UpdateCnt = UI_UPDATEVOLLVL_PERIOD;
			if(tUI_CuSetting.VolLvL.tVOL_UpdateLvL == VOL_LVL5)
			{
				uwOsdImgIdx = OSD2IMG_VOLUME_LVL5_ICON;
				break;
			}
			if(tUI_CuSetting.VolLvL.tVOL_UpdateLvL == VOL_LVL0)
				ADO_SetDacMute(DAC_MR_0p5DB_1SAMPLE, ADO_OFF);
			uwOsdImgIdx = OSD2IMG_VOLUME_LVL0_ICON+(++tUI_CuSetting.VolLvL.tVOL_UpdateLvL);
            ADO_SetDacR2RVol(tUI_VOLTable[tUI_CuSetting.VolLvL.tVOL_UpdateLvL]);
			break;
		}
		case UP_ARROW:
		{
//			uint32_t ulUI_BLTable[] = {0x118, 0x200, 0x400, 0x600, 0x0800, 0xA00};
//			tUI_CuSetting.BriLvL.ubBL_UpdateCnt = UI_UPDATEBRILVL_PERIOD;
//			if(tUI_CuSetting.BriLvL.tBL_UpdateLvL == BL_LVL5)
//			{
//				uwOsdImgIdx = OSD2IMG_BRIGHT_LVL5_ICON;
//				break;
//			}
//			uwOsdImgIdx = OSD2IMG_BRIGHT_LVL0_ICON+(++tUI_CuSetting.BriLvL.tBL_UpdateLvL);
//			LCD_BACKLIGHT_CTRL(ulUI_BLTable[tUI_CuSetting.BriLvL.tBL_UpdateLvL]);
//			break;
			return;
		}
		case DOWN_ARROW:
		{
//			uint32_t ulUI_BLTable[] = {0x118, 0x200, 0x400, 0x600, 0x0800, 0xA00};
//			tUI_CuSetting.BriLvL.ubBL_UpdateCnt = UI_UPDATEBRILVL_PERIOD;
//			if(tUI_CuSetting.BriLvL.tBL_UpdateLvL == BL_LVL0)
//			{
//				uwOsdImgIdx = OSD2IMG_BRIGHT_LVL0_ICON;
//				break;
//			}
//			uwOsdImgIdx = OSD2IMG_BRIGHT_LVL0_ICON+(--tUI_CuSetting.BriLvL.tBL_UpdateLvL);
//			LCD_BACKLIGHT_CTRL(ulUI_BLTable[tUI_CuSetting.BriLvL.tBL_UpdateLvL]);
//			break;
			return;
		}
		case ENTER_ARROW:
            if(ubUI_DispChangeFlag) 
                return;
			if(UI_PHOTOCAP_MODE == tUI_CuSetting.tVdoMode)
			{
				KNL_RecordAct_t tUI_CapAct = {KNL_RECORDFUNC_DISABLE, NULL,};

				tUI_CapAct.tRecordFunc  	= KNL_PHOTO_CAPTURE;
				tUI_CapAct.pRecordStsNtyCb 	= UI_PhotoCaptureFinish;
				tKNL_ExecRecordFunc(tUI_CapAct);
			}
            else if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (REC_MANUAL == tUI_CuSetting.RecInfo.tREC_Mode ))
            {
                UI_VideoRecordingExec(((UI_REC_START == tUI_RecPlayAct.tRecAct)?UI_REC_STOP:UI_REC_START));
            }
			return;
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwOsdImgIdx, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart = uwOSD_GetHSize() - tOsdImgInfo.uwHSize;
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
	tUI_State = UI_SHOWSTSICON_STATE;
}
//------------------------------------------------------------------------------
void UI_DrawMenuPage(void)
{
	uint16_t uwMenuOsdImg[UI_MENUICON_NUM] = {OSD2IMG_CAMNOR_MENUICON, OSD2IMG_PAIRNOR_MENUICON, OSD2IMG_RECNOR_MENUICON, OSD2IMG_PLYNOR_MENUICON, OSD2IMG_SETTINGNOR_MENUICON};
	uint16_t uwDisplayImgIdx = 0;
	uint8_t i;
	OSD_IMG_INFO tOsdImgInfo[UI_MENUICON_NUM*4];

	UI_ClearCamConnectStatusFlag();
	tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_MENU, 1, &tOsdImgInfo[0]);
	tOSD_Img1(&tOsdImgInfo[0], OSD_QUEUE);
	uwMenuOsdImg[tUI_MenuItem.ubItemIdx] += UI_ICON_HIGHLIGHT;
	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMNOR_MENUICON, (UI_MENUICON_NUM*4), &tOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	for(i = 0; i < UI_MENUICON_NUM; i++)
	{
		uwDisplayImgIdx = uwMenuOsdImg[i] - OSD2IMG_CAMNOR_MENUICON;
		tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
		uwDisplayImgIdx += UI_WRICON_OFFSET;
		tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_MENUWR_ICON, 1, &tOsdImgInfo[0]);	
	tOSD_Img2(&tOsdImgInfo[0], OSD_UPDATE);
	OSD_Weight(OSD_WEIGHT_8DIV8);
}
//------------------------------------------------------------------------------
void UI_Menu(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwMenuOsdImg[UI_MENUICON_NUM] = {OSD2IMG_CAMNOR_MENUICON, OSD2IMG_PAIRNOR_MENUICON, OSD2IMG_RECNOR_MENUICON,  OSD2IMG_PLYNOR_MENUICON, OSD2IMG_SETTINGNOR_MENUICON};
	switch(tArrowKey)
	{
		case UP_ARROW:
			return;
		case DOWN_ARROW:
			return;
		case LEFT_ARROW:
			if(tUI_MenuItem.ubItemIdx == CAMERAS_ITEM)
				return;
			tUI_MenuItem.ubItemPreIdx = tUI_MenuItem.ubItemIdx;
			tUI_MenuItem.ubItemIdx--;
			break;
		case RIGHT_ARROW:
			if(tUI_MenuItem.ubItemIdx == SETTING_ITEM)
				return;
			tUI_MenuItem.ubItemPreIdx = tUI_MenuItem.ubItemIdx;
			tUI_MenuItem.ubItemIdx++;
			break;
		case ENTER_ARROW:
			//! Check tUI_MenuItem.ubItemIdx
			//! Draw Sub menu page (if record and photo page, check select camera number
			UI_SubMenu(ENTER_ARROW);
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwMenuOsdImg[tUI_MenuItem.ubItemPreIdx], 1, &tOsdImgInfo);		
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwMenuOsdImg[tUI_MenuItem.ubItemPreIdx]+UI_WRICON_OFFSET, 1, &tOsdImgInfo);			
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	//! Draw highlight icon
	uwMenuOsdImg[tUI_MenuItem.ubItemIdx] += UI_ICON_HIGHLIGHT;
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwMenuOsdImg[tUI_MenuItem.ubItemIdx], 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwMenuOsdImg[tUI_MenuItem.ubItemIdx]+UI_WRICON_OFFSET, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
#define CAMS_SET_ITEM_OFFSET	46
void UI_DrawCamsSubMenuPage(void)
{
	OSD_IMG_INFO tCamsSubIcon, tCamsOsdImgInfo[8], tCamsItemOsdImgInfo[8];
	UI_CamNum_t tCamSelNum = tCamSelect.tCamNum4CamSetSub, tCamNum;
	uint16_t uwCamsOsdImg[CAM_4T] = {OSD2IMG_CAMSCAM1NOR_ICON, OSD2IMG_CAMSCAM2NOR_ICON, OSD2IMG_CAMSCAM3NOR_ICON, OSD2IMG_CAMSCAM4NOR_ICON};
	uint16_t uwCamImgIdx;
	OSD_RESULT tOsdRet = OSD_OK;

	tOsdRet  = tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMS_SUBMENUICON, 1, &tCamsSubIcon);
	tOsdRet |= tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMSCAM1NOR_ICON, (tUI_CuSetting.ubTotalCamNum*2), &tCamsOsdImgInfo[0]);
	tOsdRet |= tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMSFLIPNOR_ITEM, 8, &tCamsItemOsdImgInfo[0]);
	if(tOsdRet)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	if((tUI_CamStatus[tCamSelNum].ulCAM_ID == INVALID_ID) ||
	   (tUI_CamStatus[tCamSelNum].tCamConnSts == CAM_OFFLINE))
	{
		for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
		{
			if((tUI_CamStatus[tCamNum].ulCAM_ID != INVALID_ID) &&
			   (tUI_CamStatus[tCamNum].tCamConnSts == CAM_ONLINE))
			{
				tCamSelect.tCamNum4CamSetSub = tCamNum;
				tCamSelNum = tCamSelect.tCamNum4CamSetSub;
				break;
			}
		}
	}
	uwCamsOsdImg[tCamSelNum] += UI_ICON_HIGHLIGHT;
	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		uwCamImgIdx = uwCamsOsdImg[tCamNum] - OSD2IMG_CAMSCAM1NOR_ICON;
		tOSD_Img2(&tCamsOsdImgInfo[uwCamImgIdx], OSD_QUEUE);
	}
	tOSD_Img2(&tCamsItemOsdImgInfo[0], OSD_QUEUE);
	tOSD_Img2(&tCamsItemOsdImgInfo[2], OSD_QUEUE);
	uwCamImgIdx = (4 + (tUI_CamStatus[tCamSelNum].tCamImgFlip * 2));
	tOSD_Img2(&tCamsItemOsdImgInfo[uwCamImgIdx], OSD_QUEUE);
	uwCamImgIdx = (4 + (tUI_CamStatus[tCamSelNum].tCamImgMirror * 2));
	tCamsItemOsdImgInfo[uwCamImgIdx].uwYStart += CAMS_SET_ITEM_OFFSET;
	tOSD_Img2(&tCamsItemOsdImgInfo[uwCamImgIdx], OSD_QUEUE);
	tOSD_Img2(&tCamsSubIcon, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_DrawPairingSubMenuPage(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwSubMenuItemOsdImg[PAIRITEM_MAX] = {OSD2IMG_PAIRCAMHL_ITEM, OSD2IMG_DELCAMNOR_ITEM};
	uint8_t i;
	for(i = 0; i < PAIRITEM_MAX; i++)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubMenuItemOsdImg[i], 1, &tOsdImgInfo);		
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIR_SUBMENUICON, 1, &tOsdImgInfo);	
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_DrawRecordSubMenuPage(void)
{
	OSD_IMG_INFO tOsdImgInfo[15];
	uint16_t uwDisplayImgIdx = 0;
	uint8_t ubRecModeItemIdx = 7, ubRecTimeItemIdx = 11;;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC1_SUBMENUICON, 15, &tOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
	tOSD_Img2(&tOsdImgInfo[2], OSD_QUEUE);
	tOSD_Img2(&tOsdImgInfo[3], OSD_QUEUE);
	tOSD_Img2(&tOsdImgInfo[5], OSD_QUEUE);
	uwDisplayImgIdx = ubRecModeItemIdx + tUI_CuSetting.RecInfo.tREC_Mode;
	tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
	uwDisplayImgIdx = ubRecTimeItemIdx + tUI_CuSetting.RecInfo.tREC_Time;
	tOSD_Img2(&tOsdImgInfo[uwDisplayImgIdx], OSD_QUEUE);
	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC1OPTMARKNOR_ICON, 2, &tOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	tOSD_Img2(&tOsdImgInfo[1], OSD_QUEUE);
	tOsdImgInfo[0].uwYStart += 70;
	tOSD_Img2(&tOsdImgInfo[0], OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_DrawPhotoSubMenuPage(void)
{
}
//------------------------------------------------------------------------------
void UI_DrawPlaybackSubMenuPage(void)
{
	ubUI_RecSubMenuFlag = TRUE;
	UI_DrawDCIMFolderMenu();
}
//------------------------------------------------------------------------------
void UI_DrawPowerSaveSubMenuPage(void)
{
}
//------------------------------------------------------------------------------
void UI_DrawScanDuty(UI_IconType_t tIconType, uint8_t ubDuty)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint8_t ubUnits = 0, ubTens = 0;

	if((ubDuty < UI_SCAN_DUTY_MIN) || (ubDuty > UI_SCAN_DUTY_MAX))
		return;
	ubTens  = ubDuty / 10;
	ubUnits = ubDuty - (ubTens * 10);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_NUMBER0NOR_ICON + (ubTens * 2) + tIconType), 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart = 596;
	tOsdImgInfo.uwYStart = 292;
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_NUMBER0NOR_ICON + (ubUnits * 2) + tIconType), 1, &tOsdImgInfo);	
	tOsdImgInfo.uwXStart = 596 + tOsdImgInfo.uwHSize;
	tOsdImgInfo.uwYStart = 292;
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
}
//------------------------------------------------------------------------------
void UI_DrawSettingSubMenuPage(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwSubMenuItemOsdImg[SETTINGITEM_MAX] = {OSD2IMG_CAMSMODEHL_ITEM, OSD2IMG_DTNOR_ITEM, OSD2IMG_AUTOSCANNOR_ITEM, OSD2IMG_SCANDUTYNOR_ITEM, OSD2IMG_LLMNOR_ITEM, 0};
	uint8_t ubItemIdx;

	for(ubItemIdx = 0; ubItemIdx < (SETTINGITEM_MAX - 1); ubItemIdx++)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubMenuItemOsdImg[ubItemIdx], 1, &tOsdImgInfo);
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_CAMS1T30MODE_ITEM + tUI_CuSetting.tCamsBwMode), 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DTOPTNOR_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOsdImgInfo.uwYStart += (SCANDUTY_ITEM * 60);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	UI_DrawScanDuty(UI_ICON_NORMAL, tUI_CuSetting.AutoScan.ubScanDuty);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SCADUTYUNIT_ICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_LLMOFFNOR_ICON + tUI_CuSetting.tLLMode), 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SETTING_SUBMENUICON, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_DrawSubMenuPage(UI_MenuItemList_t MenuItem)
{
	const static UI_DrawSubMenuFuncPtr_t DrawSubMenuFunc[MENUITEM_MAX] =
	{
		UI_DrawCamsSubMenuPage,
		UI_DrawPairingSubMenuPage,
		UI_DrawRecordSubMenuPage,
		UI_DrawPlaybackSubMenuPage,
		UI_DrawSettingSubMenuPage
	};
	OSD_IMG_INFO tOsdImgInfo;

	if(NULL == DrawSubMenuFunc[MenuItem].pvFuncPtr)
		return;
	tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_SUBMENU, 1, &tOsdImgInfo);
	tOSD_Img1(&tOsdImgInfo, OSD_QUEUE);
	DrawSubMenuFunc[MenuItem].pvFuncPtr();
	tUI_State = UI_SUBMENU_STATE;
}
//------------------------------------------------------------------------------
void UI_SubMenu(UI_ArrowKey_t tArrowKey)
{
	const static UI_MenuFuncPtr_t SubMenuFunc[MENUITEM_MAX] =
	{
		UI_CameraSettingSubMenuPage,
		UI_PairingSubMenuPage,
		UI_RecordSubMenuPage,
		UI_PlaybackSubMenuPage,		
		UI_SettingSubMenuPage,
	};
	if(SubMenuFunc[tUI_MenuItem.ubItemIdx].pvFuncPtr)
		SubMenuFunc[tUI_MenuItem.ubItemIdx].pvFuncPtr(tArrowKey);
}
//------------------------------------------------------------------------------
void UI_SubSubMenu(UI_ArrowKey_t tArrowKey)
{
	const static UI_MenuFuncPtr_t SubSubMenuFunc[MENUITEM_MAX] =
	{
		NULL,
		UI_PairingSubSubMenuPage,
		UI_RecordSubSubMenuPage,
		NULL,
		UI_SettingSubSubMenuPage
	};
	if(SubSubMenuFunc[tUI_MenuItem.ubItemIdx].pvFuncPtr)
		SubSubMenuFunc[tUI_MenuItem.ubItemIdx].pvFuncPtr(tArrowKey);
}
//------------------------------------------------------------------------------
void UI_SubSubSubMenu(UI_ArrowKey_t tArrowKey)
{
	switch(tUI_MenuItem.ubItemIdx)
	{
		case PAIRING_ITEM:
			UI_PairingSubSubSubMenuPage(tArrowKey);
			break;
		case SETTING_ITEM:
			UI_SettingSysDateTimeSubSubMenuPage(tArrowKey);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_CameraSettingSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	UI_CamsSubMenuItemList_t tSubMenuItem = (UI_CamsSubMenuItemList_t)tUI_SubMenuItem[CAMERAS_ITEM].tSubMenuInfo.ubItemIdx;
	OSD_IMG_INFO tOsdImgInfo[4];
	UI_CamNum_t tCamSelNum;
	UI_MenuAct_t tMenuAct;

	if(tUI_State == UI_MAINMENU_STATE)
	{
		//! Draw Cameras sub menu page
		UI_DrawSubMenuPage(CAMERAS_ITEM);
		return;
	}
	if(tSubMenuItem == CAMSSELCAM_ITEM)
	{
		if((tArrowKey == LEFT_ARROW) || (tArrowKey == RIGHT_ARROW))
		{
			UI_CamNum_t tPreCamNum = tCamSelect.tCamNum4CamSetSub;
			UI_CamNum_t tNexCamNum = NO_CAM;
			tNexCamNum = UI_ChangeSelectCamNum4UiMenu(&tCamSelect.tCamNum4CamSetSub, &tArrowKey);
			if(tNexCamNum < tUI_CuSetting.ubTotalCamNum)
			{
				uint16_t uwCamImgIdx;

				//! Change camera number
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMSCAM1NOR_ICON+(tPreCamNum*2), 1, &tOsdImgInfo[0]);
				tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMSCAM1HL_ICON+(tNexCamNum*2), 1, &tOsdImgInfo[0]);
				tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMSSETDISNOR_ICON, 4, &tOsdImgInfo[0]);
				tOSD_Img2(&tOsdImgInfo[(tUI_CamStatus[tNexCamNum].tCamImgFlip * 2)], OSD_QUEUE);
				uwCamImgIdx = (tUI_CamStatus[tNexCamNum].tCamImgMirror * 2);
				tOsdImgInfo[uwCamImgIdx].uwYStart += CAMS_SET_ITEM_OFFSET;
				tOSD_Img2(&tOsdImgInfo[uwCamImgIdx], OSD_UPDATE);
				tCamSelect.tCamNum4CamSetSub = tNexCamNum;
			}
			else if((tArrowKey == LEFT_ARROW) && (TRUE == ubUI_FastStateFlag))
			{
				OSD_IMG_INFO tOsdInfo;

				tOsdInfo.uwHSize  = uwOSD_GetHSize();
				tOsdInfo.uwVSize  = uwOSD_GetVSize();
				tOsdInfo.uwXStart = 0;
				tOsdInfo.uwYStart = 0;
				OSD_EraserImg2(&tOsdInfo);
				ubUI_FastStateFlag = FALSE;
				UI_DrawDCIMFolderMenu();
			}
			return;
		}
	}
	tCamSelNum = tCamSelect.tCamNum4CamSetSub;
	if((tUI_CamStatus[tCamSelNum].ulCAM_ID == INVALID_ID) ||
	   (tUI_CamStatus[tCamSelNum].tCamConnSts == CAM_OFFLINE))
		return;
	tMenuAct = UI_KeyEventMap2SubMenuInfo(&tArrowKey, &tUI_SubMenuItem[CAMERAS_ITEM]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
		{
			uint16_t uwSubMenuItemOsdImg[CAMSITEM_MAX] = {OSD2IMG_CAMSFLIPNOR_ITEM, OSD2IMG_CAMSFLIPNOR_ITEM,  OSD2IMG_CAMSMIRRORNOR_ITEM};
			uint8_t ubSubMenuItemPreIdx = tUI_SubMenuItem[CAMERAS_ITEM].tSubMenuInfo.ubItemPreIdx;
			uint8_t ubSubMenuItemIdx 	= tUI_SubMenuItem[CAMERAS_ITEM].tSubMenuInfo.ubItemIdx;
			uint16_t uwCamImgIdx;

			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_CAMSSETDISNOR_ICON, 4, &tOsdImgInfo[0]);
			uwCamImgIdx = (tUI_CamStatus[tCamSelNum].tCamImgFlip * 2) + ((CAMSFLIP_ITEM == ubSubMenuItemIdx)?UI_ICON_HIGHLIGHT:UI_ICON_NORMAL);
			tOSD_Img2(&tOsdImgInfo[uwCamImgIdx], OSD_QUEUE);
			uwCamImgIdx = (tUI_CamStatus[tCamSelNum].tCamImgMirror * 2) + ((CAMSMIRROR_ITEM == ubSubMenuItemIdx)?UI_ICON_HIGHLIGHT:UI_ICON_NORMAL);
			tOsdImgInfo[uwCamImgIdx].uwYStart += CAMS_SET_ITEM_OFFSET;
			tOSD_Img2(&tOsdImgInfo[uwCamImgIdx], OSD_QUEUE);
			UI_DrawHLandNormalIcon(uwSubMenuItemOsdImg[ubSubMenuItemPreIdx], (uwSubMenuItemOsdImg[ubSubMenuItemIdx] + ((!ubSubMenuItemIdx)?UI_ICON_NORMAL:UI_ICON_HIGHLIGHT)));
			break;
		}
		case DRAW_MENUPAGE:
			if(tArrowKey == ENTER_ARROW)
			{
				UI_CUReqCmd_t tCamSetCmd;
				UI_CamImgFlip_t tCamFlipEn;
				UI_CamImgMirror_t tCamMirrorEn;
				uint16_t uwCamImgIdx, uwYOffset = 0;
				uint8_t ubSubMenuItemIdx = tUI_SubMenuItem[CAMERAS_ITEM].tSubMenuInfo.ubItemIdx;

				if(CAMSSELCAM_ITEM == ubSubMenuItemIdx)
					break;
				tCamSetCmd.tDS_CamNum 				= tCamSelNum;
				tCamSetCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
				tCamSetCmd.ubCmd[UI_SETTING_ITEM]   = UI_IMGPROC_SETTING;
				tCamSetCmd.ubCmd[UI_SETTING_DATA]   = (CAMSFLIP_ITEM == ubSubMenuItemIdx)?UI_IMGFLIP_SETTING:UI_IMGMIRROR_SETTING;
				if(CAMSFLIP_ITEM == ubSubMenuItemIdx)
					tCamFlipEn  = (CAMIMGFLIP_DISABLE == tUI_CamStatus[tCamSelNum].tCamImgFlip)?CAMIMGFLIP_ENABLE:CAMIMGFLIP_DISABLE;
				if(CAMSMIRROR_ITEM == ubSubMenuItemIdx)
					tCamMirrorEn = (CAMIMGMIRROR_DISABLE == tUI_CamStatus[tCamSelNum].tCamImgMirror)?CAMIMGMIRROR_ENABLE:CAMIMGMIRROR_DISABLE;
				tCamSetCmd.ubCmd[UI_SETTING_DATA+1] = (CAMSFLIP_ITEM == ubSubMenuItemIdx)?tCamFlipEn:(CAMSMIRROR_ITEM == ubSubMenuItemIdx)?tCamMirrorEn:0;
				tCamSetCmd.ubCmd_Len				= 4;
				if(UI_SendRequestToCAM(osThreadGetId(), &tCamSetCmd) != rUI_SUCCESS)
				{
					printd(DBG_ErrorLvl, "Camera Setting Fail !\n");
					return;
				}
				if(CAMSFLIP_ITEM == ubSubMenuItemIdx)
				{
					tUI_CamStatus[tCamSelNum].tCamImgFlip = tCamFlipEn;
					uwCamImgIdx = OSD2IMG_CAMSSETDISNOR_ICON + (tCamFlipEn * 2) + UI_ICON_HIGHLIGHT;
				}
				if(CAMSMIRROR_ITEM == ubSubMenuItemIdx)
				{
					tUI_CamStatus[tCamSelNum].tCamImgMirror = tCamMirrorEn;
					uwCamImgIdx  = OSD2IMG_CAMSSETDISNOR_ICON + (tCamMirrorEn * 2) + UI_ICON_HIGHLIGHT;
					uwYOffset	 = CAMS_SET_ITEM_OFFSET;
				}
				UI_UpdateDevStatusInfo();
				tOSD_GetOsdImgInfor(1, OSD_IMG2, uwCamImgIdx, 1, &tOsdImgInfo[0]);
				tOsdImgInfo[0].uwYStart += uwYOffset;
				tOSD_Img2(&tOsdImgInfo[0], OSD_UPDATE);
			}
			break;
		case EXIT_MENUFUNC:
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PairingSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	UI_MenuAct_t tMenuAct;

	if(tUI_State == UI_MAINMENU_STATE)
	{
		//! Draw Cameras sub menu page
		UI_DrawSubMenuPage(PAIRING_ITEM);
		return;
	}
	tMenuAct = UI_KeyEventMap2SubMenuInfo(&tArrowKey, &tUI_SubMenuItem[PAIRING_ITEM]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
		{
			uint16_t uwSubMenuItemOsdImg[PAIRITEM_MAX] = {OSD2IMG_PAIRCAMNOR_ITEM, OSD2IMG_DELCAMNOR_ITEM};
			uint8_t ubSubMenuItemPreIdx = tUI_SubMenuItem[PAIRING_ITEM].tSubMenuInfo.ubItemPreIdx;
			uint8_t ubSubMenuItemIdx = tUI_SubMenuItem[PAIRING_ITEM].tSubMenuInfo.ubItemIdx;
			UI_DrawHLandNormalIcon(uwSubMenuItemOsdImg[ubSubMenuItemPreIdx], (uwSubMenuItemOsdImg[ubSubMenuItemIdx] + UI_ICON_HIGHLIGHT));
			break;
		}
		case DRAW_MENUPAGE:
		{
			//! Draw sub sub menu page
			OSD_IMG_INFO tOsdImgInfo, tCamRdyOsdImgInfo = {0};
			uint16_t uwSubMenuItemOsdImg[CAM_4T] = {OSD2IMG_PAIRCAM1NOR_ICON, OSD2IMG_PAIRCAM2NOR_ICON, OSD2IMG_PAIRCAM3NOR_ICON, OSD2IMG_PAIRCAM4NOR_ICON};
			uint8_t ubBuNum = tUI_CuSetting.ubTotalCamNum, i, ubUI_FirstHL = FALSE;
			uint8_t ubSubMenuItemIdx = tUI_SubMenuItem[PAIRING_ITEM].tSubMenuInfo.ubItemIdx;
			uint16_t uwIconOffset = (ubSubMenuItemIdx == DELCAM_ITEM)?70:0;
			uint16_t uwRDY_YStart = 0, uwOsdImgIdx;

			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRRDYMASK_ICON, 1, &tCamRdyOsdImgInfo);
			uwRDY_YStart = tCamRdyOsdImgInfo.uwYStart;
			if(ubSubMenuItemIdx == PAIRCAM_ITEM)
			{
				uint16_t uwItemOffset = ubBuNum * 55;
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DELCAMNOR_ITEM, 1, &tOsdImgInfo);
				OSD_EraserImg2(&tOsdImgInfo);
				tOsdImgInfo.uwYStart += uwItemOffset;
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				for(i = CAM1; i < ubBuNum; i++)
				{
					if(tUI_CamStatus[i].ulCAM_ID == INVALID_ID)
					{
						if(FALSE == ubUI_FirstHL)
						{
							uwSubMenuItemOsdImg[i] += UI_ICON_HIGHLIGHT;
							ubUI_FirstHL = TRUE;
						}
						tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubMenuItemOsdImg[i], 1, &tOsdImgInfo);
					}
					else
					{
						uwOsdImgIdx = uwSubMenuItemOsdImg[i]+UI_ICON_READY;
						if(FALSE == ubUI_FirstHL)
						{
							uwOsdImgIdx  = uwSubMenuItemOsdImg[i]+UI_ICON_HIGHLIGHT;
							ubUI_FirstHL = TRUE;
						}
						tCamRdyOsdImgInfo.uwYStart = uwRDY_YStart + (i*55);
						tOSD_Img2(&tCamRdyOsdImgInfo, OSD_QUEUE);
						tOSD_GetOsdImgInfor(1, OSD_IMG2, uwOsdImgIdx, 1, &tOsdImgInfo);
					}
					tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				}
			}
			if(ubSubMenuItemIdx == DELCAM_ITEM)
			{
				for(i = CAM1; i < ubBuNum; i++)
				{
					tOSD_GetOsdImgInfor(1, OSD_IMG2, (uwSubMenuItemOsdImg[i]+((i == CAM1)?UI_ICON_HIGHLIGHT:(tUI_CamStatus[i].ulCAM_ID == INVALID_ID)?UI_ICON_NORMAL:UI_ICON_READY)), 1, &tOsdImgInfo);
					tOsdImgInfo.uwYStart += uwIconOffset;
					tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
					if(tUI_CamStatus[i].ulCAM_ID != INVALID_ID)
					{
						tCamRdyOsdImgInfo.uwYStart = uwIconOffset + uwRDY_YStart + (i*55);
						tOSD_Img2(&tCamRdyOsdImgInfo, OSD_QUEUE);						
					}
				}
			}
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIROPTMASK_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwYStart += uwIconOffset;
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			tUI_State = UI_SUBSUBMENU_STATE;
			break;
		}
		case EXIT_MENUFUNC:
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PairingUpdateSubSubMenuItemIndex(UI_SubMenuItem_t *ptSubSubMenuItem, uint8_t *Update_Flag)
{
	ptSubSubMenuItem->ubFirstItem 			 = CAM1;
	ptSubSubMenuItem->tSubMenuInfo.ubItemIdx = CAM1;
	*Update_Flag = TRUE;
}
//------------------------------------------------------------------------------
void UI_PairingDrawSubSubMenuItem(UI_PairSubMenuItemList_t *ptSubMenuItem, UI_SubMenuItem_t *ptSubSubMenuItem)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwSubSubMenuItemOsdImg[CAM_4T] = {OSD2IMG_PAIRCAM1NOR_ICON, OSD2IMG_PAIRCAM2NOR_ICON, OSD2IMG_PAIRCAM3NOR_ICON, OSD2IMG_PAIRCAM4NOR_ICON};
	uint16_t uwIconOffset = (*ptSubMenuItem == DELCAM_ITEM)?70:0, uwYStart = 0;
	uint8_t ubSubSubMenuItemPreIdx = ptSubSubMenuItem->tSubMenuInfo.ubItemPreIdx;
	uint8_t ubSubSubMenuItemIdx    = ptSubSubMenuItem->tSubMenuInfo.ubItemIdx;
	switch(*ptSubMenuItem)
	{
		case PAIRCAM_ITEM:
		case DELCAM_ITEM:
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIROPTMASK_ICON, 1, &tOsdImgInfo);
			uwYStart = tOsdImgInfo.uwYStart;
			tOsdImgInfo.uwYStart += (uwIconOffset + (ubSubSubMenuItemPreIdx * 55));
			OSD_EraserImg2(&tOsdImgInfo);
			tOsdImgInfo.uwYStart = uwYStart + (uwIconOffset + (ubSubSubMenuItemIdx * 55));
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, (uwSubSubMenuItemOsdImg[ubSubSubMenuItemPreIdx]+((tUI_CamStatus[ubSubSubMenuItemPreIdx].ulCAM_ID != INVALID_ID)?UI_ICON_READY:UI_ICON_NORMAL)), 1, &tOsdImgInfo);								
			tOsdImgInfo.uwYStart += uwIconOffset;
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuItemOsdImg[ubSubSubMenuItemIdx]+UI_ICON_HIGHLIGHT, 1, &tOsdImgInfo);											
			tOsdImgInfo.uwYStart += uwIconOffset;
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PairingSubSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	static UI_PairSubSubMenuItem_t tPairSubSubMenuItem =
	{
		{
		   { 0, CAM_4T, { 0, 0 } },
		   { 0, CAM_4T, { 0, 0 } },
		},
	};
	static uint8_t ubUI_PairStsUpdateFlag = FALSE;
	UI_PairSubMenuItemList_t tSubMenuItem = (UI_PairSubMenuItemList_t)tUI_SubMenuItem[PAIRING_ITEM].tSubMenuInfo.ubItemIdx;
	UI_MenuAct_t tMenuAct;
	OSD_IMG_INFO tOsdImgInfo;

	if((FALSE == ubUI_PairStsUpdateFlag) && (tSubMenuItem == PAIRCAM_ITEM))
		UI_PairingUpdateSubSubMenuItemIndex(&tPairSubSubMenuItem.tPairS[tSubMenuItem], &ubUI_PairStsUpdateFlag);
	tPairSubSubMenuItem.tPairS[tSubMenuItem].ubItemCount = tUI_CuSetting.ubTotalCamNum;
	tMenuAct = UI_KeyEventMap2SubSubMenuInfo(&tArrowKey, &tPairSubSubMenuItem.tPairS[tSubMenuItem]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
			UI_PairingDrawSubSubMenuItem(&tSubMenuItem, &tPairSubSubMenuItem.tPairS[tSubMenuItem]);
			break;
		case EXECUTE_MENUFUNC:
		{
			if(tSubMenuItem == PAIRCAM_ITEM)
			{
				if(tUI_CuSetting.ubTotalCamNum == DISPLAY_1T1R)
				{
					APP_EventMsg_t tUI_PairMessage = {0};

					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRINGSINGLE_ICON, 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
					tPairInfo.ubDrawFlag = TRUE;
					UI_DisableScanMode();
					tUI_State = UI_PAIRING_STATE;
					tUI_PairMessage.ubAPP_Event 	 = APP_PAIRING_START_EVENT;
					tUI_PairMessage.ubAPP_Message[0] = 2;		//! Message Length
					tUI_PairMessage.ubAPP_Message[1] = tPairInfo.tPairSelCam = CAM1;
					tUI_PairMessage.ubAPP_Message[2] = DISP_1T;
					tUI_PairMessage.ubAPP_Message[3] = FALSE;
					UI_SendMessageToAPP(&tUI_PairMessage);
				}
				else if(tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)
				{
					tPairInfo.tDispLocation = DISP_LEFT;
					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRLEFTWINDOW_ICON, 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
					tPairInfo.tPairSelCam = (UI_CamNum_t)tPairSubSubMenuItem.tPairS[tSubMenuItem].tSubMenuInfo.ubItemIdx;
					tUI_State = UI_SUBSUBSUBMENU_STATE;
				}
				else if(tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)
				{
					tPairInfo.tDispLocation = DISP_H_L;
					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRHLWINDOW_ICON, 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
					tPairInfo.tPairSelCam = (UI_CamNum_t)tPairSubSubMenuItem.tPairS[tSubMenuItem].tSubMenuInfo.ubItemIdx;
					tUI_State = UI_SUBSUBSUBMENU_STATE;
				}
			}
			if(tSubMenuItem == DELCAM_ITEM)
			{
				OSD_IMG_INFO tDelOsdInfo;
				uint16_t uwSubMenuItemOsdImg[CAM_4T] = {OSD2IMG_PAIRCAM1HL_ICON, OSD2IMG_PAIRCAM2HL_ICON, OSD2IMG_PAIRCAM3HL_ICON, OSD2IMG_PAIRCAM4HL_ICON};
				uint16_t uwIconOffset = 70;
				UI_CamNum_t tUI_DelCam = (UI_CamNum_t)tPairSubSubMenuItem.tPairS[tSubMenuItem].tSubMenuInfo.ubItemIdx, tSwCamNum;

				if(INVALID_ID == tUI_CamStatus[tUI_DelCam].ulCAM_ID)
					break;
				tUI_CuSetting.tAdoSrcCamNum  = (tUI_CuSetting.tAdoSrcCamNum == tUI_DelCam)?NO_CAM:tUI_CuSetting.tAdoSrcCamNum;
				if(tCamViewSel.tCamViewPool[0] == tUI_DelCam)
				{
					for(tSwCamNum = CAM1; tSwCamNum < tUI_CuSetting.ubTotalCamNum; tSwCamNum++)
					{
					#ifdef RTC676x
						if((tSwCamNum != tUI_DelCam) &&
						   (tUI_CamStatus[tSwCamNum].ulCAM_ID != INVALID_ID))
					#else
						if((tSwCamNum != tUI_DelCam) &&
						   (tUI_CamStatus[tSwCamNum].ulCAM_ID != INVALID_ID) &&
						   (tUI_CamStatus[tSwCamNum].tCamConnSts == CAM_ONLINE))
					#endif
						{
							UI_ClearCamConnectStatusFlag();
							if((SINGLE_VIEW == tCamViewSel.tCamViewType))
							{
								tCamViewSel.tCamViewPool[0] = tSwCamNum;
								tUI_CuSetting.tAdoSrcCamNum = tSwCamNum;
								UI_SwitchCameraSource();
								break;
							}
							else
							{
								UI_SwitchAudioSource(tSwCamNum);
								break;
							}
						}
					}
				}
				UI_UnBindCam(tUI_DelCam);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubMenuItemOsdImg[tUI_DelCam], 1, &tOsdImgInfo);
				tDelOsdInfo.uwHSize  = 55;
				tDelOsdInfo.uwVSize  = 55;
				tDelOsdInfo.uwXStart = 595;
				tDelOsdInfo.uwYStart = tOsdImgInfo.uwYStart + uwIconOffset;
				OSD_EraserImg2(&tDelOsdInfo);
				tOsdImgInfo.uwYStart += uwIconOffset;
				tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			}
			break;
		}
		case EXIT_MENUFUNC:
		{
			OSD_IMG_INFO tOsdImgInfo;

			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRCAM1NOR_ICON, 1, &tOsdImgInfo);
			if(tSubMenuItem == PAIRCAM_ITEM)
			{
				tOsdImgInfo.uwHSize   = 367;
				tOsdImgInfo.uwVSize   = 450;
				tOsdImgInfo.uwXStart  = 293;
				OSD_EraserImg2(&tOsdImgInfo);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DELCAMNOR_ITEM, 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			}
			if(tSubMenuItem == DELCAM_ITEM)
			{
				tOsdImgInfo.uwHSize   = 367;
				tOsdImgInfo.uwVSize   = 450;
				tOsdImgInfo.uwXStart  = 293;
				tOsdImgInfo.uwYStart  = 287;
				OSD_EraserImg2(&tOsdImgInfo);
			}
			memset(&tPairSubSubMenuItem.tPairS[tSubMenuItem].tSubMenuInfo, 0, sizeof(UI_MenuItem_t));
			ubUI_PairStsUpdateFlag = FALSE;
			tUI_State = UI_SUBMENU_STATE;
			break;
		}
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PairingSubSubSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwPairWinOsdImgIdx;

	switch(tArrowKey)
	{
		case UP_ARROW:
			if(tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)
			{
				if((tPairInfo.tDispLocation == DISP_UPPER_LEFT) || (tPairInfo.tDispLocation == DISP_UPPER_RIGHT))
					return;
				if((tPairInfo.tDispLocation == DISP_H_L) || (tPairInfo.tDispLocation == DISP_H_R) || (tPairInfo.tDispLocation == DISP_H_CU))
					return;				
				tPairInfo.tDispLocation = DISP_H_CU;
				break;
			}
			return;
		case DOWN_ARROW:
			if(tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)
			{
				if((tPairInfo.tDispLocation == DISP_LOWER_LEFT) || (tPairInfo.tDispLocation == DISP_LOWER_RIGHT))
					return;
				if((tPairInfo.tDispLocation == DISP_H_L) || (tPairInfo.tDispLocation == DISP_H_R) || (tPairInfo.tDispLocation == DISP_H_CL))
					return;	
				tPairInfo.tDispLocation = DISP_H_CL;
				break;
			}
			return;
		case LEFT_ARROW:
			if(tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)
			{
				if((tPairInfo.tDispLocation == DISP_UPPER_LEFT) || (tPairInfo.tDispLocation == DISP_LOWER_LEFT))
					return;
				if(tPairInfo.tDispLocation == DISP_H_L)
					return;
				tPairInfo.tDispLocation = (tPairInfo.tDispLocation == DISP_H_R)?DISP_H_CU:DISP_H_L;
			}
			else if(tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)
			{
				if(tPairInfo.tDispLocation == DISP_LEFT)
					return;
				tPairInfo.tDispLocation = DISP_LEFT;
			}
			break;
		case RIGHT_ARROW:
			if(tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)
			{
				if((tPairInfo.tDispLocation == DISP_UPPER_RIGHT) || (tPairInfo.tDispLocation == DISP_LOWER_RIGHT))
					return;
				if(tPairInfo.tDispLocation == DISP_H_R)
					return;
				tPairInfo.tDispLocation = (tPairInfo.tDispLocation == DISP_H_L)?DISP_H_CU:DISP_H_R;
			}
			else if(tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)
			{
				if(tPairInfo.tDispLocation == DISP_RIGHT)
					return;
				tPairInfo.tDispLocation = DISP_RIGHT;
			}
			break;
		case ENTER_ARROW:
		{
			APP_EventMsg_t tUI_PairMessage = {0};
			uint16_t uwIconXoffset = (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?(tPairInfo.tDispLocation == DISP_H_R)?123:0:0;
			uint16_t uwIconYoffset = (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?(tPairInfo.tDispLocation == DISP_H_CL)?60:0:
								     (tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)?30:0;
			uint16_t uwPairIconOsdImgIdx = OSD2IMG_PAIRINGC_STS1_ICON;

			uwPairIconOsdImgIdx = (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?
							      ((tPairInfo.tDispLocation == DISP_H_L) || (tPairInfo.tDispLocation == DISP_H_R))?OSD2IMG_PAIRINGHS_STS1_ICON:OSD2IMG_PAIRINGC_STS1_ICON:uwPairIconOsdImgIdx;
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwPairIconOsdImgIdx, 1, &tOsdImgInfo);
			if(tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)
				tOsdImgInfo.uwXStart = (tPairInfo.tDispLocation == DISP_LEFT)?(tOsdImgInfo.uwXStart - 40):(tOsdImgInfo.uwXStart + 43);
			else
				tOsdImgInfo.uwXStart += uwIconXoffset;
			tOsdImgInfo.uwYStart += uwIconYoffset;
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			tPairInfo.ubDrawFlag = TRUE;
			UI_DisableScanMode();
			tUI_State = UI_PAIRING_STATE;
			tUI_PairMessage.ubAPP_Event 	 = APP_PAIRING_START_EVENT;
			tUI_PairMessage.ubAPP_Message[0] = 2;		//! Message Length
			tUI_PairMessage.ubAPP_Message[1] = tPairInfo.tPairSelCam;
			tUI_PairMessage.ubAPP_Message[2] = tPairInfo.tDispLocation;
			tUI_PairMessage.ubAPP_Message[3] = FALSE;
			UI_SendMessageToAPP(&tUI_PairMessage);
			return;
		}
		case EXIT_ARROW:
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRHLWINDOW_ICON, 1, &tOsdImgInfo);
			OSD_EraserImg2(&tOsdImgInfo);
			tUI_State = UI_SUBSUBMENU_STATE;
			return;
		default:
			return;
	}
	uwPairWinOsdImgIdx = OSD2IMG_PAIRHLWINDOW_ICON + (tPairInfo.tDispLocation - DISP_H_L);
	uwPairWinOsdImgIdx = (tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)?(OSD2IMG_PAIRLEFTWINDOW_ICON + (tPairInfo.tDispLocation - DISP_LEFT)):uwPairWinOsdImgIdx;
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwPairWinOsdImgIdx, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
#define PAIRING_ICON_NUM	2
void UI_DrawPairingStatusIcon(void)
{
	static OSD_IMG_INFO tPairOsdImgInfo[PAIRING_ICON_NUM] = {0};
	uint16_t uwPairIconOsdImgIdx;
	uint16_t uwIconXoffset = 0;
	uint16_t uwIconYoffset = 0;
	uint16_t uwIconXStart  = 0;
	uint16_t uwIconYStart  = 0;
	static uint8_t ubIconOffset = 0;

	if(FALSE == tPairInfo.ubDrawFlag)
		return;
	if(FALSE == tUI_CuSetting.IconSts.ubRdPairIconFlag)
	{
		uwPairIconOsdImgIdx = (tUI_CuSetting.ubTotalCamNum == DISPLAY_1T1R)?OSD2IMG_PAIRINGSINGLE_ICON:
							  (tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)?OSD2IMG_PAIRINGC_STS1_ICON:
							  (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?OSD2IMG_PAIRINGC_STS1_ICON:OSD2IMG_PAIRINGSINGLE_ICON;
		uwPairIconOsdImgIdx = (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?
							  ((tPairInfo.tDispLocation == DISP_H_L) || (tPairInfo.tDispLocation == DISP_H_R))?OSD2IMG_PAIRINGHS_STS1_ICON:OSD2IMG_PAIRINGC_STS1_ICON:uwPairIconOsdImgIdx;
		if(tOSD_GetOsdImgInfor(1, OSD_IMG2, uwPairIconOsdImgIdx, PAIRING_ICON_NUM, &tPairOsdImgInfo[0]) != OSD_OK)
		{
			printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
			return;
		}
		tUI_CuSetting.IconSts.ubRdPairIconFlag 	= TRUE;
		ubIconOffset     						= 1;
	}	
	uwIconXoffset = (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?(tPairInfo.tDispLocation == DISP_H_R)?123:0:uwIconYoffset;
	uwIconYoffset = (tUI_CuSetting.ubTotalCamNum == DISPLAY_4T1R)?(tPairInfo.tDispLocation == DISP_H_CL)?60:0:
					(tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)?30:0;
	uwIconXStart = tPairOsdImgInfo[ubIconOffset].uwXStart;
	uwIconYStart = tPairOsdImgInfo[ubIconOffset].uwYStart;
	if(tUI_CuSetting.ubTotalCamNum == DISPLAY_2T1R)
		tPairOsdImgInfo[ubIconOffset].uwXStart = (tPairInfo.tDispLocation == DISP_LEFT)?(tPairOsdImgInfo[ubIconOffset].uwXStart - 40):(tPairOsdImgInfo[ubIconOffset].uwXStart + 43);
	else
		tPairOsdImgInfo[ubIconOffset].uwXStart += uwIconXoffset;
	tPairOsdImgInfo[ubIconOffset].uwYStart += uwIconYoffset;
	tOSD_Img2(&tPairOsdImgInfo[ubIconOffset], OSD_UPDATE);
	tPairOsdImgInfo[ubIconOffset].uwXStart = uwIconXStart;
	tPairOsdImgInfo[ubIconOffset].uwYStart = uwIconYStart;
	ubIconOffset = (++ubIconOffset == PAIRING_ICON_NUM)?0:ubIconOffset;
}
//------------------------------------------------------------------------------
void UI_ReportPairingResult(UI_Result_t tResult)
{
	OSD_IMG_INFO tOsdImgInfo, tEraseOsdImgInfo;
	APP_EventMsg_t tUI_UnindBuMsg = {0};
	UI_CamNum_t tCamNum;
	uint16_t uwPairIconOsdImgIdx = 0;
	uint16_t uwIconYStart  = 0;

	tPairInfo.ubDrawFlag = FALSE;
	uwPairIconOsdImgIdx = (tUI_CuSetting.ubTotalCamNum == DISPLAY_1T1R)?OSD2IMG_PAIRINGSINGLE_ICON:OSD2IMG_PAIRHLWINDOW_ICON;
	uwIconYStart		= (tUI_CuSetting.ubTotalCamNum == DISPLAY_1T1R)?(tPairInfo.tPairSelCam*55):0;
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwPairIconOsdImgIdx, 1, &tEraseOsdImgInfo);
	tEraseOsdImgInfo.uwYStart += uwIconYStart;
	switch(tResult)
	{
		case rUI_SUCCESS:
			if((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) ||
			   (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum))
			{
				if(!tUI_CuSetting.ubPairedCamNum)
				{
					if((SINGLE_VIEW == tCamViewSel.tCamViewType) || (DUAL_VIEW == tCamViewSel.tCamViewType))
					{
						tCamViewSel.tCamViewPool[0] = tPairInfo.tPairSelCam;
						tCamViewSel.tCamViewPool[1] = ((tPairInfo.tPairSelCam + 1) >= ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?CAM_2T:CAM_4T))?CAM1:
													   ((UI_CamNum_t)(tPairInfo.tPairSelCam + 1));
						if((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (DUAL_VIEW == tCamViewSel.tCamViewType))
							UI_SwitchCameraSource();
					}
				}
				else if((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (DUAL_VIEW == tCamViewSel.tCamViewType))
				{
					UI_CamNum_t tCamPoolNum = tCamViewSel.tCamViewPool[1];

					if((INVALID_ID == tUI_CamStatus[tCamPoolNum].ulCAM_ID) && (tCamPoolNum != tPairInfo.tPairSelCam))
					{
						tCamViewSel.tCamViewPool[1] = tPairInfo.tPairSelCam;
						UI_SwitchCameraSource();
					}
				}
			}
			tUI_CuSetting.ubPairedCamNum += (tUI_CuSetting.ubPairedCamNum >= tUI_CuSetting.ubTotalCamNum)?0:1;
			tUI_CamStatus[tPairInfo.tPairSelCam].ulCAM_ID = tPairInfo.tPairSelCam;
			tUI_CamStatus[tPairInfo.tPairSelCam].tCamDispLocation = tPairInfo.tDispLocation;
			for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
			{
				if(tCamNum == tPairInfo.tPairSelCam)
					continue;
				if((INVALID_ID != tUI_CamStatus[tCamNum].ulCAM_ID) &&
				   (tUI_CamStatus[tCamNum].tCamDispLocation == tPairInfo.tDispLocation))
				{
					tUI_UnindBuMsg.ubAPP_Event 		= APP_UNBIND_CAM_EVENT;
					tUI_UnindBuMsg.ubAPP_Message[0] = 1;		//! Message Length
					tUI_UnindBuMsg.ubAPP_Message[1] = tCamNum;
					UI_SendMessageToAPP(&tUI_UnindBuMsg);
					tUI_CamStatus[tCamNum].ulCAM_ID    = INVALID_ID;
					tUI_CamStatus[tCamNum].tCamConnSts = CAM_OFFLINE;
					tUI_CuSetting.ubPairedCamNum -= (tUI_CuSetting.ubPairedCamNum == 0)?0:1;
					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRRDYMASK_ICON, 1, &tOsdImgInfo);
					tOsdImgInfo.uwYStart += (tCamNum*55);
					OSD_EraserImg2(&tOsdImgInfo);
					tOSD_GetOsdImgInfor(1, OSD_IMG2, ((OSD2IMG_PAIRCAM1NOR_ICON+(tCamNum*3))), 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
					UI_ResetDevSetting(tCamNum);
					UI_ChkPreviewCamSrc4UnBind(tCamNum);
				}
			}
			if((DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum) ||
			   (NO_CAM == tUI_CuSetting.tAdoSrcCamNum) ||
			   (INVALID_ID == tUI_CamStatus[tUI_CuSetting.tAdoSrcCamNum].ulCAM_ID))
				tUI_CuSetting.tAdoSrcCamNum = tPairInfo.tPairSelCam;
			OSD_EraserImg2(&tEraseOsdImgInfo);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, ((OSD2IMG_PAIRCAM1NOR_ICON+(tPairInfo.tPairSelCam*3))+UI_ICON_READY), 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRRDYMASK_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwYStart += (tPairInfo.tPairSelCam*55);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			UI_PairingSubSubMenuPage(DOWN_ARROW);
			UI_ResetDevSetting(tPairInfo.tPairSelCam);
			UI_UpdateDevStatusInfo();
			break;
		case rUI_FAIL:
			OSD_EraserImg2(&tEraseOsdImgInfo);
			break;
		default:
			break;
	}
	tUI_State = UI_SUBSUBMENU_STATE;
}
//------------------------------------------------------------------------------
void UI_ReportAppPairingResult(UI_Result_t tResult)
{
	UI_CamNum_t tCamNum;

	UI_ClearOsdImage();
	tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
	UI_ClearCamConnectStatusFlag();
	switch(tResult)
	{
		case rUI_SUCCESS:
			tUI_CuSetting.ubPairedCamNum += (tUI_CuSetting.ubPairedCamNum >= tUI_CuSetting.ubTotalCamNum)?0:1;
			tUI_CamStatus[tPairInfo.tPairSelCam].ulCAM_ID = tPairInfo.tPairSelCam;
			tUI_CamStatus[tPairInfo.tPairSelCam].tCamDispLocation = tPairInfo.tDispLocation;
			for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
			{
				if(tCamNum == tPairInfo.tPairSelCam)
					continue;
				if((INVALID_ID != tUI_CamStatus[tCamNum].ulCAM_ID) &&
				   (tUI_CamStatus[tCamNum].tCamDispLocation == tPairInfo.tDispLocation))
				{
					APP_EventMsg_t tUI_UnindBuMsg = {0};

					tUI_UnindBuMsg.ubAPP_Event 		= APP_UNBIND_CAM_EVENT;
					tUI_UnindBuMsg.ubAPP_Message[0] = 1;		//! Message Length
					tUI_UnindBuMsg.ubAPP_Message[1] = tCamNum;
					UI_SendMessageToAPP(&tUI_UnindBuMsg);
					tUI_CamStatus[tCamNum].ulCAM_ID    = INVALID_ID;
					tUI_CamStatus[tCamNum].tCamConnSts = CAM_OFFLINE;
					tUI_CuSetting.ubPairedCamNum -= (tUI_CuSetting.ubPairedCamNum == 0)?0:1;
					UI_ResetDevSetting(tCamNum);
				}
			}
			if((DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum) ||
			   (NO_CAM == tUI_CuSetting.tAdoSrcCamNum) ||
			   (INVALID_ID == tUI_CamStatus[tUI_CuSetting.tAdoSrcCamNum].ulCAM_ID))
				tUI_CuSetting.tAdoSrcCamNum = tPairInfo.tPairSelCam;
			UI_ResetDevSetting(tPairInfo.tPairSelCam);
			UI_UpdateDevStatusInfo();
			break;
		default:
			break;
	}
	ubUI_StopUpdateStsBarFlag = FALSE;
	tUI_State = UI_DISPLAY_STATE;
}
//------------------------------------------------------------------------------
void UI_SetLdDispStatus(UI_OsdLdDispSts_t tDispSts)
{
	osSemaphoreWait(osUI_OsdLdStsUpdSem, osWaitForever);
	tUI_OsdLdDispSts = tDispSts;
	osSemaphoreRelease(osUI_OsdLdStsUpdSem);
}
//------------------------------------------------------------------------------
UI_OsdLdDispSts_t UI_GetLdDispStatus(void)
{
	UI_OsdLdDispSts_t tDispSts;

	osSemaphoreWait(osUI_OsdLdStsUpdSem, osWaitForever);
	tDispSts = tUI_OsdLdDispSts;
	osSemaphoreRelease(osUI_OsdLdStsUpdSem);
	return tDispSts;
}
//------------------------------------------------------------------------------
void UI_ClearRecordStatusOsdImg(void)
{
	OSD_IMG_INFO tRecEreOsdImgInfo;

	tRecEreOsdImgInfo.uwXStart = 0;
	tRecEreOsdImgInfo.uwYStart = 40;
	tRecEreOsdImgInfo.uwHSize  = 110;
	tRecEreOsdImgInfo.uwVSize  = 40;
	OSD_EraserImg2(&tRecEreOsdImgInfo);
}
//------------------------------------------------------------------------------
static void UI_OsdLoadingDisplayThread(void const *argument)
{
	uint32_t ulUI_OsdLdWaitTickTime = osWaitForever;
	uint16_t uwUI_OsdLdDispSte;
	uint8_t ubLdOsdIdx = 0;
	uint8_t ubUI_RecChgImgFlag = TRUE;
	uint8_t ubFlag = 0;
	OSD_IMG_INFO tLdOsdImg[17], tWorkOsdImg[8], tRecOsdImgInfo[3];
	OSD_RESULT tLdOsdImgRdRet = OSD_OK, tWorkOsdImgRdRet = OSD_OK, tRecOsdImgRdRet = OSD_OK;

	tLdOsdImgRdRet 	 = tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_LOADING1_P1_ICON, 16, &tLdOsdImg);
	tWorkOsdImgRdRet = tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_WORKING_P1_ICON, 8, &tWorkOsdImg);
	tRecOsdImgRdRet  = tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_RECORDINGNACT_ICON, 3, &tRecOsdImgInfo);
	if((OSD_OK != tLdOsdImgRdRet) || (OSD_OK != tWorkOsdImgRdRet) || (OSD_OK != tRecOsdImgRdRet))
		printd(DBG_ErrorLvl, "[%d:%d:%d]Load OSD Image FAIL, pls check (%d) !\n", tLdOsdImgRdRet, tWorkOsdImgRdRet, tRecOsdImgRdRet, __LINE__);
	while(1)
	{
		osMessageGet(osUI_OsdLdDispQueue, &uwUI_OsdLdDispSte, ulUI_OsdLdWaitTickTime);
		switch(uwUI_OsdLdDispSte)
		{
			case UI_SEARCH_DCIMFOLDER:
			case UI_SEARCH_RECFILES:
				ubLdOsdIdx = 0;
				while(UI_OSDLDDISP_ON == UI_GetLdDispStatus())
				{
					tOSD_Img2(&tLdOsdImg[ubLdOsdIdx++], OSD_UPDATE);
					ubLdOsdIdx = (ubLdOsdIdx >= 16)?0:ubLdOsdIdx;
					osDelay(250);
				}
				tLdOsdImg[16].uwXStart = 420;
				tLdOsdImg[16].uwYStart = 209;
				tLdOsdImg[16].uwHSize  = 160;
				tLdOsdImg[16].uwVSize  = 183;
				OSD_EraserImg2(&tLdOsdImg[16]);
				uwUI_OsdLdDispSte = UI_LD_DEFU;
				break;
			case UI_SDCARD_FORMAT:
			{
				uint16_t uwTmpXStart, uwTmpYStart;
				ubLdOsdIdx = 0;
				uwTmpXStart = tWorkOsdImg[ubLdOsdIdx].uwXStart;
				uwTmpYStart = tWorkOsdImg[ubLdOsdIdx].uwYStart;
				while(UI_OSDLDDISP_ON == UI_GetLdDispStatus())
				{
					if(UI_SD_NRDY == tUI_SdCardSts)
					{
						tWorkOsdImg[ubLdOsdIdx].uwXStart = 462;
						tWorkOsdImg[ubLdOsdIdx].uwYStart = 279;
					}
					tOSD_Img2(&tWorkOsdImg[ubLdOsdIdx], OSD_UPDATE);
					tWorkOsdImg[ubLdOsdIdx].uwXStart = uwTmpXStart;
					tWorkOsdImg[ubLdOsdIdx].uwYStart = uwTmpYStart;
					ubLdOsdIdx = (++ubLdOsdIdx >= 8)?0:ubLdOsdIdx;
					osDelay(250);
				}
				uwUI_OsdLdDispSte = UI_LD_DEFU;
				break;
			}
			default:
				if(((APP_LINK_STATE == tUI_SyncAppState)) && (UI_DISPLAY_STATE == tUI_State) && (LCD_JPEG_DISABLE == tLCD_GetJpegDecoderStatus()))
				{
					if(UI_REC_START == tUI_RecPlayAct.tRecAct)
					{
						tOSD_Img2(((FALSE == ubUI_RecChgImgFlag)?&tRecOsdImgInfo[0]:&tRecOsdImgInfo[1]), OSD_QUEUE);
						ubUI_RecChgImgFlag = (FALSE == ubUI_RecChgImgFlag)?TRUE:FALSE;
						if (!ubFlag)
						{
							tOSD_Img2(&tRecOsdImgInfo[2], OSD_UPDATE);
							ubFlag = 1;
						}
						else
							OSD_UpdateQueueBuf();
						ulUI_OsdLdWaitTickTime = 500;
					}
					else
					{
						UI_ClearRecordStatusOsdImg();
						ubUI_RecChgImgFlag	   = FALSE;
						ubFlag = 0;
						ulUI_OsdLdWaitTickTime = osWaitForever;
					}
				}
				else
				{
					ulUI_OsdLdWaitTickTime = 200;
					ubUI_RecChgImgFlag 	   = TRUE;
					ubFlag = 0;
				}
				break;
		}
	}
}
//------------------------------------------------------------------------------
static void UI_FuncsExecuteThread(void const *argument)
{
	UI_FuncExecMsg_t tUI_FuncsExecMsg;
	uint8_t ubUI_FuncsExecRet = rUI_SUCCESS;
	while(1)
	{
		osMessageGet(osUI_FuncsExecQue, &tUI_FuncsExecMsg, osWaitForever);
		switch(tUI_FuncsExecMsg.uwFunc)
		{
			case UI_SDCARDFMT_ACT:
			{
				uint16_t uwLdState = UI_SDCARD_FORMAT;

				if(UI_SD_NRDY == tUI_SdCardSts)
				{
					OSD_IMG_INFO tOsdImgInfo;

					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SDFINGBG_ICON, 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				}
				UI_SetLdDispStatus(UI_OSDLDDISP_ON);
				osMessagePut(osUI_OsdLdDispQueue, &uwLdState, 0);
				ubUI_FuncsExecRet = (FORMAT_FAIL == FS_MediaFormat(KNL_GetFsMedia()))?rUI_FAIL:rUI_SUCCESS;
				UI_SetLdDispStatus(UI_OSDLDDISP_OFF);
				if((rUI_SUCCESS == ubUI_FuncsExecRet) &&
				   ((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode)))
					UI_VideoRecordingExec(UI_REC_START);
				break;
			}
			case UI_PERDBGRPT_ACT:
				UI_DisplayTrxInfo(tUI_FuncsExecMsg);
				continue;
			default:
				continue;
		}
		osMessagePut(osUI_FuncsFinExecQue, &ubUI_FuncsExecRet, 0);
	}
}
//------------------------------------------------------------------------------
void UI_SetRecImgColor(UI_RecImgColor_t tColorNum)
{
	static UI_RecImgColor_t tUI_RecImgColor = UI_RECIMG_DEFU;
	uint8_t i;
	
	if(tUI_RecImgColor == tColorNum)
		return;
	for(i = 0; i < 10; i++)
		tUI_RecOsdImgDB.uwUI_RecNumArray[i] = (tColorNum <= UI_RECIMG_COLOR5)?((OSD2IMG_FILE_C1_NUM0 + (tColorNum * 10)) + i):
																			   (OSD2IMG_FILE_C6_NUM0 + ((tColorNum - UI_RECIMG_COLOR6) * 66) + i);
	tUI_RecOsdImgInfo.pNumImgIdxArray = tUI_RecOsdImgDB.uwUI_RecNumArray;
	for(i = 0; i < 26; i++)
	{
		tUI_RecOsdImgDB.uwUI_RecUpperLetterArray[i] = (tColorNum <= UI_RECIMG_COLOR5)?((OSD2IMG_FILE_C1_UPA + (tColorNum * 26)) + i):
																				       (OSD2IMG_FILE_C6_UPA + ((tColorNum - UI_RECIMG_COLOR6) * 66) + i);
		tUI_RecOsdImgDB.uwUI_RecLowerLetterArray[i] = (tColorNum <= UI_RECIMG_COLOR5)?((OSD2IMG_FILE_C1_LWA + (tColorNum * 26)) + i):
																					   (OSD2IMG_FILE_C6_LWA + ((tColorNum - UI_RECIMG_COLOR6) * 66) + i);
	}
	tUI_RecOsdImgInfo.pUpperLetterImgIdxArray = tUI_RecOsdImgDB.uwUI_RecUpperLetterArray;
	tUI_RecOsdImgInfo.pLowerLetterImgIdxArray = tUI_RecOsdImgDB.uwUI_RecLowerLetterArray;
	for(i = 0; i < 4; i++)
		tUI_RecOsdImgDB.uwUI_RecSymbolArray[i] = (tColorNum <= UI_RECIMG_COLOR5)?((OSD2IMG_FILE_C1_COLON + (tColorNum * 4)) + i):
																				  (OSD2IMG_FILE_C6_COLON + ((tColorNum - UI_RECIMG_COLOR6) * 66) + i);
	tUI_RecOsdImgInfo.pSymbolImgIdxArray = tUI_RecOsdImgDB.uwUI_RecSymbolArray;
	tUI_RecImgColor = tColorNum;
}	
//------------------------------------------------------------------------------
void UI_SearchDCIMFolder(void)
{
	uint16_t uwLdState = UI_SEARCH_DCIMFOLDER;

	UI_SetLdDispStatus(UI_OSDLDDISP_ON);
	osMessagePut(osUI_OsdLdDispQueue, &uwLdState, 0);
	osDelay(200);
	tUI_RecFoldersInfo.uwTotalRecFolderNum = ulKNL_GetSortingFolders(KNL_REAL_FLD,SORT_BY_NAME_DESCENDING,&tUI_RecFoldersInfo.tRecFolderInfo[0]);
	UI_SetLdDispStatus(UI_OSDLDDISP_OFF);
	osDelay(350);
}
//------------------------------------------------------------------------------
void UI_ListDCIMFolderInfo(uint16_t uwStartFileIdx, uint16_t uwEndFileIdx, OSD_UPDATE_TYP tUpdateMode)
{
	OSD_IMG_INFO tRecOsdImgInfo[2];
	uint16_t uwRecXStart[2] = {0, 0}, uwRecYStart[2] = {0, 0};
	uint8_t ubRecFolderIdx, ubOpenOsdIdx = 0;
	uint16_t uwIdx;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC_FOLDERCLOSE_ICON, 2, &tRecOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	uwRecXStart[0] = tRecOsdImgInfo[0].uwXStart;
	uwRecYStart[0] = tRecOsdImgInfo[0].uwYStart;
	uwRecXStart[1] = tRecOsdImgInfo[1].uwXStart;
	uwRecYStart[1] = tRecOsdImgInfo[1].uwYStart;
	for(uwIdx = uwStartFileIdx; uwIdx < uwEndFileIdx; uwIdx++)
	{
		UI_SetRecImgColor((tUI_RecFoldersInfo.uwRecFolderSelIdx == uwIdx)?UI_RECIMG_COLOR6:UI_RECIMG_COLOR5);
		ubOpenOsdIdx = (tUI_RecFoldersInfo.uwRecFolderSelIdx == uwIdx)?1:0;
		ubRecFolderIdx = uwIdx % REC_FOLDER_LIST_MAXNUM;
		tRecOsdImgInfo[ubOpenOsdIdx].uwXStart += ((ubRecFolderIdx % 5) * 180);
		tRecOsdImgInfo[ubOpenOsdIdx].uwYStart += ((ubRecFolderIdx / 5) * 220);
		tOSD_Img2(&tRecOsdImgInfo[ubOpenOsdIdx], OSD_QUEUE);
		OSD_ImagePrintf(OSD_IMG_ROTATION_0, (72 + ((ubRecFolderIdx % 5) * 180)), (248 + ((ubRecFolderIdx / 5) * 220)), tUI_RecOsdImgInfo, tUpdateMode, tUI_RecFoldersInfo.tRecFolderInfo[uwIdx].FldName.chName);
		tRecOsdImgInfo[ubOpenOsdIdx].uwXStart = uwRecXStart[ubOpenOsdIdx];
		tRecOsdImgInfo[ubOpenOsdIdx].uwYStart = uwRecYStart[ubOpenOsdIdx];
	}
}
//------------------------------------------------------------------------------
void UI_DrawDCIMFolderMenu(void)
{
	OSD_IMG_INFO tRecBgOsdImgInfo, tRecOsdImgInfo;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_SUBRECFILEMENU, 1, &tRecBgOsdImgInfo) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_SUBMENUICON, 1, &tRecOsdImgInfo) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	tUI_State = (TRUE == ubUI_RecSubMenuFlag)?UI_SUBMENU_STATE:UI_RECFOLDER_SEL_STATE;
	OSD_Weight(OSD_WEIGHT_8DIV8);
#if !APP_FS_FILE_LIST_STYLE
	tOSD_Img1(&tRecBgOsdImgInfo, OSD_QUEUE);
#else
	if(KNL_ThmShowInfo.ubInFldListFlg==1)
	{
		KNL_ThmShowInfo.ubInFldListFlg = 0;
		tOSD_Img1(&tRecBgOsdImgInfo, OSD_QUEUE);
	}
#endif
	tOSD_Img2(&tRecOsdImgInfo, OSD_UPDATE);
	UI_SearchDCIMFolder();
	if(tUI_RecFoldersInfo.uwTotalRecFolderNum)
		UI_ListDCIMFolderInfo(0, ((tUI_RecFoldersInfo.uwTotalRecFolderNum < REC_FOLDER_LIST_MAXNUM)?tUI_RecFoldersInfo.uwTotalRecFolderNum:REC_FOLDER_LIST_MAXNUM), OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_DCIMFolderSelection(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tFolderSelOsdImgInfo[2], tOsdImgInfo;
	uint8_t ubUI_RecFolderIdx = 0, ubUI_PrevRecFolderIdx = 0;
	uint8_t ubRefreshFldIconFlag = FALSE, ubRefreshFldIdx, ubFldChkIdx;
	uint16_t uwRecSelIdx;

	if((!tUI_RecFoldersInfo.uwTotalRecFolderNum) && (EXIT_ARROW != tArrowKey))
		return;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC_FOLDERCLOSE_ICON, 2, &tFolderSelOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	uwRecSelIdx = tUI_RecFoldersInfo.uwRecFolderSelIdx;
	ubUI_RecFolderIdx = (uwRecSelIdx % REC_FOLDER_LIST_MAXNUM);
	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(!(ubUI_RecFolderIdx % 5))
				return;
			ubUI_PrevRecFolderIdx = ubUI_RecFolderIdx;
			ubUI_RecFolderIdx     = (ubUI_PrevRecFolderIdx - 1);
			--tUI_RecFoldersInfo.uwRecFolderSelIdx;
			break;
		case RIGHT_ARROW:
			if((((ubUI_RecFolderIdx % 5) + 1) >= 5) || ((uwRecSelIdx + 1) >= tUI_RecFoldersInfo.uwTotalRecFolderNum)) 
				return;
			ubUI_PrevRecFolderIdx = ubUI_RecFolderIdx;
			ubUI_RecFolderIdx     = (ubUI_PrevRecFolderIdx + 1);
			++tUI_RecFoldersInfo.uwRecFolderSelIdx;
			break;
		case UP_ARROW:
			if(tUI_RecFoldersInfo.uwRecFolderSelIdx < 5)
				return;
			ubUI_PrevRecFolderIdx = ubUI_RecFolderIdx;
			ubUI_RecFolderIdx    -= 5;
			ubRefreshFldIdx = (tUI_RecFoldersInfo.uwRecFolderSelIdx > REC_FOLDER_LIST_MAXNUM)?((tUI_RecFoldersInfo.uwRecFolderSelIdx % REC_FOLDER_LIST_MAXNUM) >= 5)?0:(tUI_RecFoldersInfo.uwRecFolderSelIdx % REC_FOLDER_LIST_MAXNUM):0;
			ubRefreshFldIconFlag  = (!((tUI_RecFoldersInfo.uwRecFolderSelIdx - ubRefreshFldIdx) % REC_FOLDER_LIST_MAXNUM))?TRUE:FALSE;
			tUI_RecFoldersInfo.uwRecFolderSelIdx -= 5;
			break;
		case DOWN_ARROW:
			ubFldChkIdx = (ubUI_RecFolderIdx / 5)?(uwRecSelIdx - (uwRecSelIdx % 5) + 5):(uwRecSelIdx + 5);
        	if(ubFldChkIdx >= tUI_RecFoldersInfo.uwTotalRecFolderNum)
				return;
			ubUI_PrevRecFolderIdx = ubUI_RecFolderIdx;
			ubUI_RecFolderIdx    += 5;
			tUI_RecFoldersInfo.uwRecFolderSelIdx = ((tUI_RecFoldersInfo.uwRecFolderSelIdx + 5) >= tUI_RecFoldersInfo.uwTotalRecFolderNum)?
													 (((tUI_RecFoldersInfo.uwRecFolderSelIdx + 5) / REC_FOLDER_LIST_MAXNUM) * REC_FOLDER_LIST_MAXNUM):(tUI_RecFoldersInfo.uwRecFolderSelIdx + 5);
			ubRefreshFldIdx = (tUI_RecFoldersInfo.uwRecFolderSelIdx > REC_FOLDER_LIST_MAXNUM)?((tUI_RecFoldersInfo.uwRecFolderSelIdx % REC_FOLDER_LIST_MAXNUM) >= 5)?0:(tUI_RecFoldersInfo.uwRecFolderSelIdx % REC_FOLDER_LIST_MAXNUM):0;
			ubRefreshFldIconFlag  = (!((tUI_RecFoldersInfo.uwRecFolderSelIdx - ubRefreshFldIdx) % REC_FOLDER_LIST_MAXNUM))?TRUE:FALSE;
			break;
		case ENTER_ARROW:
#if !APP_FS_FILE_LIST_STYLE
			tOsdImgInfo.uwXStart = 72;
			tOsdImgInfo.uwYStart = 123;
			tOsdImgInfo.uwHSize  = 866;
			tOsdImgInfo.uwVSize  = 400;
			OSD_EraserImg2(&tOsdImgInfo);
#else
			tOsdImgInfo.uwXStart = 0;
			tOsdImgInfo.uwYStart = 0;
			tOsdImgInfo.uwHSize  = 1280;
			tOsdImgInfo.uwVSize  = 720;
			OSD_EraserImg2(&tOsdImgInfo);
			UI_ClearOsdImage();
 			if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (UI_REC_START == tUI_RecPlayAct.tRecAct))
			{
				UI_VideoRecordingExec(UI_REC_STOP);
			}
			KNL_ThumbnailSwtichView();
#endif
			UI_DrawRecordFileMenu();
			return;
		case EXIT_ARROW:
			tUI_RecFoldersInfo.uwRecFolderSelIdx = 0;
			if(APP_LOSTLINK_STATE == tUI_SyncAppState)
			{
				UI_ClearOsdImage();
				tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
				UI_ClearCamConnectStatusFlag();
				tUI_State = UI_DISPLAY_STATE;
				return;
			}
			tOsdImgInfo.uwXStart = 56;
			tOsdImgInfo.uwYStart = 51;
			tOsdImgInfo.uwHSize  = 882;
			tOsdImgInfo.uwVSize  = 520;
			OSD_EraserImg2(&tOsdImgInfo);
		#if 0
			UI_DrawCameraSettingMenu(UI_CAMISP_SETUP);
		#else
			UI_ClearCamConnectStatusFlag();
			UI_ClearOsdImage();
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
			tUI_State = UI_DISPLAY_STATE;
		#endif
			return;
		default:
			return;
	}
	if(TRUE == ubRefreshFldIconFlag)
	{
		uint16_t uwFldStartIdx = 0, uwFldEndIdx = 0;

		tOsdImgInfo.uwXStart = 55;
		tOsdImgInfo.uwYStart = 100;
		tOsdImgInfo.uwHSize  = 910;
		tOsdImgInfo.uwVSize  = 460;
		OSD_EraserImg2(&tOsdImgInfo);
		uwFldStartIdx = (tUI_RecFoldersInfo.uwRecFolderSelIdx / REC_FOLDER_LIST_MAXNUM) * REC_FOLDER_LIST_MAXNUM;
		if(DOWN_ARROW == tArrowKey)
		{
			uwFldEndIdx = tUI_RecFoldersInfo.uwTotalRecFolderNum - tUI_RecFoldersInfo.uwRecFolderSelIdx;
			uwFldEndIdx = (uwFldEndIdx < REC_FOLDER_LIST_MAXNUM)?tUI_RecFoldersInfo.uwTotalRecFolderNum:(uwFldStartIdx + REC_FOLDER_LIST_MAXNUM);
		}
		else
		{
			uwFldEndIdx = uwFldStartIdx + REC_FOLDER_LIST_MAXNUM;
			ubRefreshFldIdx = tUI_RecFoldersInfo.uwRecFolderSelIdx;			
		}
		if(ubRefreshFldIdx)
		{
			ubUI_PrevRecFolderIdx = 0;
			ubUI_RecFolderIdx 	  = ubRefreshFldIdx % REC_FOLDER_LIST_MAXNUM;
			ubRefreshFldIconFlag  = FALSE;
		}
		UI_ListDCIMFolderInfo(uwFldStartIdx, uwFldEndIdx, (ubRefreshFldIdx)?OSD_QUEUE:OSD_UPDATE);
	}
	if(FALSE == ubRefreshFldIconFlag)
	{
		uwRecSelIdx = (tUI_RecFoldersInfo.uwRecFolderSelIdx / REC_FOLDER_LIST_MAXNUM) * REC_FOLDER_LIST_MAXNUM;
		UI_SetRecImgColor(UI_RECIMG_COLOR5);
		tFolderSelOsdImgInfo[0].uwXStart += ((ubUI_PrevRecFolderIdx % 5) * 180);
		tFolderSelOsdImgInfo[0].uwYStart += ((ubUI_PrevRecFolderIdx / 5) * 220);
		tOSD_Img2(&tFolderSelOsdImgInfo[0], OSD_QUEUE);
		OSD_ImagePrintf(OSD_IMG_ROTATION_0, (72 + ((ubUI_PrevRecFolderIdx % 5) * 180)), (248 + ((ubUI_PrevRecFolderIdx / 5) * 220)),
						tUI_RecOsdImgInfo, OSD_QUEUE, tUI_RecFoldersInfo.tRecFolderInfo[ubUI_PrevRecFolderIdx + uwRecSelIdx].FldName.chName);
		UI_SetRecImgColor(UI_RECIMG_COLOR6);
		tFolderSelOsdImgInfo[1].uwXStart += ((ubUI_RecFolderIdx % 5) * 180);
		tFolderSelOsdImgInfo[1].uwYStart += ((ubUI_RecFolderIdx / 5) * 220);
		tOSD_Img2(&tFolderSelOsdImgInfo[1], OSD_QUEUE);
		OSD_ImagePrintf(OSD_IMG_ROTATION_0, (72 + ((ubUI_RecFolderIdx % 5) * 180)), (248 + ((ubUI_RecFolderIdx / 5) * 220)),
						tUI_RecOsdImgInfo, OSD_UPDATE, tUI_RecFoldersInfo.tRecFolderInfo[ubUI_RecFolderIdx + uwRecSelIdx].FldName.chName);
	}
}
//------------------------------------------------------------------------------
void UI_StopPlayRecordFile(uint8_t ubPlayRet)
{
	KNL_RecordAct_t tUI_PlayAct = {KNL_RECORDFUNC_DISABLE, NULL,};

	switch(ubPlayRet)
	{
		case KNL_VDOPLAY_STOP:
            if(tUI_RecPlayAct.tPlaySts != UI_RECFILE_STOP)
            {
    			tUI_RecPlayAct.tPlaySts = UI_RECFILE_STOP;
    			UI_RecordPlayListSelection(DOWN_ARROW);
            }
			break;
		default:
			if(UI_RECFILE_PLAY == tUI_RecPlayAct.tPlaySts)
			{
				printd(DBG_ErrorLvl, "Video Play Err !\n");
				tUI_PlayAct.tRecordFunc = KNL_RECORDFUNC_DISABLE;
                tUI_PlayAct.pRecordStsNtyCb = NULL;
    			tKNL_ExecRecordFunc(tUI_PlayAct);
				UI_RecordPlayListSelection(EXIT_ARROW);
			}
			else if((UI_RECPLAYDISPTYPE_SEL_STATE == tUI_State) || (UI_RECFILES_SEL_STATE == tUI_State))
			{
				OSD_IMG_INFO tRecPlayOsdImgInfo;

				tUI_PlayAct.tRecordFunc = KNL_RECORDFUNC_DISABLE;
                tUI_PlayAct.pRecordStsNtyCb = NULL;
    			tKNL_ExecRecordFunc(tUI_PlayAct);
				tRecPlayOsdImgInfo.uwXStart = 50;
				tRecPlayOsdImgInfo.uwYStart = 150;
				tRecPlayOsdImgInfo.uwHSize  = 892;
				tRecPlayOsdImgInfo.uwVSize  = 435;
				OSD_EraserImg2(&tRecPlayOsdImgInfo);
				UI_DrawRecordFileMenu();
			}
			break;
	}
}
//------------------------------------------------------------------------------
void UI_StartPlayRecordFile(UI_RecPlayDispType_t tPlayDispType)
{
	OSD_IMG_INFO tRecPlayOsdImgInfo[12];
	KNL_RecordAct_t tUI_PlayAct = {KNL_RECORDFUNC_DISABLE, NULL,};
	KNL_ROLE tRecRoleNum;
	UI_CamNum_t tRecCamNum;
	uint16_t uwRecFileIndex, uwIdx;
	uint8_t ubImgIdx = 0, ubPlayIdx = 0;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_RECPLAYLISTBG, 1, &tRecPlayOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC_PAUSENOR_ICON, 10, &tRecPlayOsdImgInfo[1]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	tUI_RecPlayAct.ubPlayMode = tPlayDispType;
	if(UI_RECPLAYLIST_STATE == tUI_State)
	{
		tUI_RecPlayAct.tPlaySts = UI_RECFILE_PLAY;
		ubPLY_Jump(PLY_JUMP_RESTART);
		KNL_ResetLcdChannel();
		tOSD_Img2(&tRecPlayOsdImgInfo[2], OSD_UPDATE);
	}
	else
	{
		uwRecFileIndex 				= tUI_RecFilesInfo.uwRecFileSelIdx;
		tUI_PlayAct.tRecordFunc  	= KNL_VIDEO_PLAY;
		tUI_PlayAct.pRecordStsNtyCb = UI_StopPlayRecordFile;
		if(UI_RECPLAY_SINGLEVIEW == tPlayDispType)
		{
			tUI_PlayAct.tPlayDispTye = KNL_DISP_SINGLE;
			tUI_PlayAct.ulVideoPlayIdx[0] = uwRecFileIndex;
			tUI_PlayAct.ubPlayFileNum = 1;
			ubPLY_AdoChannelSet(tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.SrcNum);
		}
		else
		{
			tUI_PlayAct.tPlayDispTye = (KNL_DISP_TYPE)tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.SubHidnInfo.ubPreviewMode;
			for(tRecCamNum = CAM1; tRecCamNum <= CAM4; tRecCamNum++)
				tUI_RecPlayAct.tVdoPlayCam[tRecCamNum] = NO_CAM;
			tRecRoleNum = VDO_KNLSrcNumMap2KNLRoleNum((KNL_SRC)tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.SrcNum);
			if(KNL_NONE != tRecRoleNum)
			{
				APP_KNLRoleMap2CamNum(tRecRoleNum, tRecCamNum);
				tUI_RecPlayAct.tVdoPlayCam[tRecCamNum] = tRecCamNum;
				tUI_RecPlayAct.tAdoPlayCam = tRecCamNum;
				ubPLY_AdoChannelSet(tUI_RecPlayAct.tAdoPlayCam);
			}
			tUI_PlayAct.ubPlayFileNum = 0;
			for(uwIdx = 0; uwIdx < tUI_RecFilesInfo.uwTotalRecFileNum; uwIdx++)
			{
				if(tUI_PlayAct.ubPlayFileNum)
				{
					 if(++ubPlayIdx > 4)
						break;
				}
				if(tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.uwGroupIdx == tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.uwGroupIdx)
				{
					tRecRoleNum = VDO_KNLSrcNumMap2KNLRoleNum((KNL_SRC)tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.SrcNum);
					if(KNL_NONE != tRecRoleNum)
					{
						APP_KNLRoleMap2CamNum(tRecRoleNum, tRecCamNum);
						tUI_RecPlayAct.tVdoPlayCam[tRecCamNum] = tRecCamNum;
					}
					tUI_PlayAct.ulVideoPlayIdx[tUI_PlayAct.ubPlayFileNum++] = uwIdx;
				}
			}
		}
		UI_DisableScanMode();
		if(KNL_OK == tKNL_ExecRecordFunc(tUI_PlayAct))
		{
			tUI_RecPlayAct.tPlaySts = UI_RECFILE_PLAY;
			tUI_State = UI_RECPLAYLIST_STATE;
			tRecPlayOsdImgInfo[11].uwHSize  = uwOSD_GetHSize();
			tRecPlayOsdImgInfo[11].uwVSize  = uwOSD_GetVSize();
			tRecPlayOsdImgInfo[11].uwXStart = 0;
			tRecPlayOsdImgInfo[11].uwYStart = 0;
			OSD_EraserImg1(&tRecPlayOsdImgInfo[11]);
			OSD_Weight(OSD_WEIGHT_6DIV8);
			tOSD_Img1(&tRecPlayOsdImgInfo[0], OSD_QUEUE);
			for(ubImgIdx = 3; ubImgIdx < 10; ubImgIdx+=2)
				tOSD_Img2(&tRecPlayOsdImgInfo[ubImgIdx], OSD_QUEUE);
			tOSD_Img2(&tRecPlayOsdImgInfo[2], OSD_UPDATE);
		}
		else
			tUI_RecPlayAct.tPlaySts = UI_RECFILE_STOP;
	}
}
//------------------------------------------------------------------------------
void UI_PlayDispTypeSelection(UI_ArrowKey_t tArrowKey)
{
	static UI_RecPlayDispType_t tUI_PlyDispTypeSel = UI_RECPLAY_MULTIVIEW;
	UI_RecPlayDispType_t tPrevPlyDispTypeSel;
	uint16_t uwRecPlayDispTypeImgIdx[2] = {OSD2IMG_RECFILEMULTIVIEWNOR_ICON, OSD2IMG_RECFILESIGNLEVIEWNOR_ICON};

	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(UI_RECPLAY_MULTIVIEW == tUI_PlyDispTypeSel)
				return;
			tPrevPlyDispTypeSel = tUI_PlyDispTypeSel;
			tUI_PlyDispTypeSel  = UI_RECPLAY_MULTIVIEW;
			break;
		case RIGHT_ARROW:
			if(UI_RECPLAY_SINGLEVIEW == tUI_PlyDispTypeSel)
				return;
			tPrevPlyDispTypeSel = tUI_PlyDispTypeSel;
			tUI_PlyDispTypeSel  = UI_RECPLAY_SINGLEVIEW;
			break;
		case ENTER_ARROW:
			UI_StartPlayRecordFile(tUI_PlyDispTypeSel);
			tUI_PlyDispTypeSel = UI_RECPLAY_MULTIVIEW;
			return;
		case EXIT_ARROW:
		{
			OSD_IMG_INFO tOsdImgInfo;

			tOsdImgInfo.uwXStart = 50;
			tOsdImgInfo.uwYStart = 150;
			tOsdImgInfo.uwHSize  = 892;
			tOsdImgInfo.uwVSize  = 393;
			OSD_EraserImg2(&tOsdImgInfo);
			UI_DrawRecordFileMenu();
			tUI_PlyDispTypeSel = UI_RECPLAY_MULTIVIEW;
			return;
		}
		default:
			return;
	}
	UI_DrawHLandNormalIcon(uwRecPlayDispTypeImgIdx[tPrevPlyDispTypeSel], (uwRecPlayDispTypeImgIdx[tUI_PlyDispTypeSel] + UI_ICON_HIGHLIGHT));
}
//------------------------------------------------------------------------------
void UI_PlayRecordFile(uint16_t uwRecFileIndex)
{
    if(ubPLY_GetOpMode() == PLY_MODE_R)
    {
        printd(DBG_ErrorLvl, "PLY Fail(Now Recording) \n");
        return;
    }
	if(!memcmp(tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FileName.chExt, "JPG", 3))
	{
		KNL_RecordAct_t tUI_PlayAct = {KNL_RECORDFUNC_DISABLE, NULL,};

		tUI_PlayAct.tRecordFunc  	= KNL_PHOTO_PLAY;
		tUI_PlayAct.pRecordStsNtyCb = UI_PhotoPlayFinish;
		
		memset(&tUI_PlayAct.tPhotoPlayInfo.FileName, 0, sizeof(tUI_PlayAct.tPhotoPlayInfo.FileName));
		memcpy(&tUI_PlayAct.tPhotoPlayInfo.FileName, &tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FileName, sizeof(tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FileName));
		tUI_PlayAct.tPhotoPlayInfo.SrcNum =(FS_SRC_NUM)(tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.SrcNum + FS_JPG_SRC_0);
		tUI_PlayAct.tPhotoPlayInfo.ulFirstClus = tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.ulFirstClus;
		tUI_PlayAct.tPhotoPlayInfo.ulFileSize = tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.ullFileSize;
		tUI_PlayAct.tPhotoPlayInfo.NoFatChainFlag = tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.NoFatChainFlag;
        UI_DisableScanMode();
		if(KNL_OK == tKNL_ExecRecordFunc(tUI_PlayAct))
			tUI_State = UI_PHOTOPLAYNRDY_STATE;
		else
			printd(DBG_ErrorLvl, "Photo play err !\n");
	}
	else if(!memcmp(tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FileName.chExt, "MP4", 3))
	{
		if(KNL_DISP_SINGLE == tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.SubHidnInfo.ubPreviewMode)
		{
			UI_StartPlayRecordFile(UI_RECPLAY_SINGLEVIEW);
		}
		else
		{
			OSD_IMG_INFO tRecPlayDispOsdImgInfo[5];

			if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_RECFILEDISPTYPE_BG, 5, &tRecPlayDispOsdImgInfo[0]) != OSD_OK)
			{
				printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
				return;
			}
			tOSD_Img2(&tRecPlayDispOsdImgInfo[0], OSD_QUEUE);
			tOSD_Img2(&tRecPlayDispOsdImgInfo[2], OSD_QUEUE);
			tOSD_Img2(&tRecPlayDispOsdImgInfo[3], OSD_UPDATE);
			tUI_State = UI_RECPLAYDISPTYPE_SEL_STATE;
		}
	}
}
//------------------------------------------------------------------------------
uint8_t UI_DeleteRecordFile(uint16_t uwRecFileIndex)
{
    FS_KNL_MANUAL_DEL_PROCESS_t tUI_DelAct; 
    uint8_t ubFsTimeout = 150;
	FS_MEDIA_SEL MediaSel;

	MediaSel = KNL_GetFsMedia();
	
	tUI_DelAct.MediaSel = MediaSel;
    memset(&tUI_DelAct.FldName, 0, sizeof(tUI_DelAct.FldName));
    memset(&tUI_DelAct.FileName, 0, sizeof(tUI_DelAct.FileName));
	memcpy(&tUI_DelAct.FldName, &tUI_RecFoldersInfo.tRecFolderInfo[tUI_RecFoldersInfo.uwRecFolderSelIdx].FldName, sizeof(tUI_RecFoldersInfo.tRecFolderInfo[tUI_RecFoldersInfo.uwRecFolderSelIdx].FldName));
	memcpy(&tUI_DelAct.FileName, &tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FileName, sizeof(tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FileName));
    tUI_DelAct.FilePath = tUI_RecFilesInfo.tRecFilesInfo[uwRecFileIndex].HidnFileInfo.FilePath;
    FS_ManualDeleteFile(&tUI_DelAct);
    while(FS_ChkManualDelStatus(MediaSel) != FS_MANUAL_DEL_OK)
	{
		osDelay(20);
		if(!--ubFsTimeout)
		{
			printd(DBG_ErrorLvl, "Delete File Err !!\n");
			return FALSE;
		}
	}
    return TRUE;
}
//------------------------------------------------------------------------------
void UI_PhotoPlayListSelection(UI_ArrowKey_t tArrowKey)
{
	KNL_RecordAct_t tUI_PlayAct = {KNL_RECORDFUNC_DISABLE, NULL,};
#if !APP_FS_FILE_LIST_STYLE
	OSD_IMG_INFO tRecPlayOsdImgInfo[2];
#else
	OSD_IMG_INFO tOsdImgInfo;
#endif
	switch(tArrowKey)
	{
		case EXIT_ARROW:
#if !APP_FS_FILE_LIST_STYLE
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_SUBRECFILEMENU, 1, &tRecPlayOsdImgInfo[0]);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_SUBMENUICON, 1, &tRecPlayOsdImgInfo[1]);
			tOSD_Img1(&tRecPlayOsdImgInfo[0], OSD_QUEUE);
			tOSD_Img2(&tRecPlayOsdImgInfo[1], OSD_QUEUE);
#else
			tOsdImgInfo.uwXStart = 0;
			tOsdImgInfo.uwYStart = 0;
			tOsdImgInfo.uwHSize  = 1280;
			tOsdImgInfo.uwVSize  = 720;
			OSD_EraserImg2(&tOsdImgInfo);
#endif
			UI_DrawRecordFileMenu();
			tUI_PlayAct.tRecordFunc = KNL_RECORDFUNC_DISABLE;
            tUI_PlayAct.pRecordStsNtyCb = NULL;
			tKNL_ExecRecordFunc(tUI_PlayAct);
			if(TRUE == tUI_CuSetting.IconSts.ubShowLostLogoFlag)
				OSD_LogoJpeg(OSDLOGO_LOSTLINK);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_DrawRecordPlayAudioSource(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwDisp2TImgIdx[4] = {OSD2IMG_SELADOCAM1ONLINE_ICON,   OSD2IMG_SELADOCAM1ONLINE_ICON,
								  OSD2IMG_SELADOCAM2_1ONLINE_ICON, OSD2IMG_SELADOCAM2_1OFFLINE_ICON};
	uint16_t uwDisp4TImgIdx[8] = {OSD2IMG_SELADOCAM1ONLINE_ICON, OSD2IMG_SELADOCAM1OFFLINE_ICON,
								  OSD2IMG_SELADOCAM2ONLINE_ICON, OSD2IMG_SELADOCAM2OFFLINE_ICON,
								  OSD2IMG_SELADOCAM3ONLINE_ICON, OSD2IMG_SELADOCAM3OFFLINE_ICON,
								  OSD2IMG_SELADOCAM4ONLINE_ICON, OSD2IMG_SELADOCAM4OFFLINE_ICON};
	uint16_t uwDisplayImgIdx;
	uint16_t uwXOffset;
	uint16_t uwXItemOffset = 142;
	UI_CamNum_t tCamNum;

	uwXOffset = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?150:0;
	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		uwDisplayImgIdx  = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?uwDisp2TImgIdx[tCamNum*2]:uwDisp4TImgIdx[tCamNum*2];
		uwDisplayImgIdx += ((NO_CAM == tUI_RecPlayAct.tVdoPlayCam[tCamNum])?1:0);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, uwDisplayImgIdx, 1, &tOsdImgInfo);
		tOsdImgInfo.uwXStart += uwXOffset;
		tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart += ((tUI_RecPlayAct.tAdoPlayCam*93) + uwXOffset + uwXItemOffset);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
	tUI_State = UI_RECPLAYADOSRC_SEL_STATE;
}
//------------------------------------------------------------------------------
void UI_RecordPlayListSelection(UI_ArrowKey_t tArrowKey)
{
	static UI_RecPlayListItem_t tUI_RecPlayListItem = UI_RECPLAYPAUSE_ITEM;
	static UI_RecPlayStatus_t tUI_RecPlaySts = UI_RECFILE_PLAY;
	static uint16_t uwRecPlayListImgIdx[UI_RECPLAYLISTITEM_MAX] = {OSD2IMG_REC_SKIPBACKWARDNOR_ICON, OSD2IMG_REC_PAUSENOR_ICON,
											                       OSD2IMG_REC_SKIPFORWARDNOR_ICON, OSD2IMG_REC_ADOSRCSELNOR_ICON};
	UI_RecPlayListItem_t tPrevRecListItem = UI_RECPLAYPAUSE_ITEM;
	OSD_IMG_INFO tRecPlayOsdImgInfo[2];

	if(UI_RECPLAYLIST_STATE != tUI_State)
		return;
	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if((UI_RECSKIPBKFWD_ITEM == tUI_RecPlayListItem)  || (UI_RECFILE_PAUSE == tUI_RecPlaySts) ||
			   (UI_RECFILE_PLAY != tUI_RecPlayAct.tPlaySts))
				return;
			tPrevRecListItem = tUI_RecPlayListItem;
			tUI_RecPlayListItem--;
			break;
		case RIGHT_ARROW:
			if(((tUI_RecPlayListItem + 1) > UI_RECSKIPFRFWD_ITEM) || (UI_RECFILE_PAUSE == tUI_RecPlaySts) ||
			   (UI_RECFILE_PLAY != tUI_RecPlayAct.tPlaySts))
				return;
			tPrevRecListItem = tUI_RecPlayListItem;
			tUI_RecPlayListItem++;
			break;
		case ENTER_ARROW:
			if(UI_RECFILE_PLAY != tUI_RecPlayAct.tPlaySts)
			{
				if(UI_RECPLAYPAUSE_ITEM == tUI_RecPlayListItem)
				{
					uwRecPlayListImgIdx[UI_RECPLAYPAUSE_ITEM] = OSD2IMG_REC_PAUSENOR_ICON;
					UI_StartPlayRecordFile((UI_RecPlayDispType_t)tUI_RecPlayAct.ubPlayMode);
				}
				return;
			}
			if(UI_RECPLAYPAUSE_ITEM == tUI_RecPlayListItem)
			{
				if(ubPLY_GetPauseStatus() == PLY_PAUSE_OFF)
				{
				    if(ubPLY_Pause(PLY_PAUSE_ON) == 0)
                        return;
					uwRecPlayListImgIdx[UI_RECPLAYPAUSE_ITEM] = OSD2IMG_REC_PLAYNOR_ICON;
					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC_PLAYHL_ICON, 1, &tRecPlayOsdImgInfo[0]);
					tOSD_Img2(&tRecPlayOsdImgInfo[0], OSD_UPDATE);
					tUI_RecPlaySts = UI_RECFILE_PAUSE;
				}
				else if(ubPLY_GetPauseStatus() == PLY_PAUSE_ON)
				{
				    if(ubPLY_Pause(PLY_PAUSE_OFF) == 0)
                        return;
					uwRecPlayListImgIdx[UI_RECPLAYPAUSE_ITEM] = OSD2IMG_REC_PAUSENOR_ICON;
					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC_PAUSEHL_ICON, 1, &tRecPlayOsdImgInfo[0]);
					tOSD_Img2(&tRecPlayOsdImgInfo[0], OSD_UPDATE);
					tUI_RecPlaySts = UI_RECFILE_PLAY;                   
				}
			}
            else if(UI_RECSKIPBKFWD_ITEM == tUI_RecPlayListItem)
			{
				ubPLY_Jump(PLY_JUMP_BWD);
			}
            else if(UI_RECSKIPFRFWD_ITEM == tUI_RecPlayListItem)
			{
				ubPLY_Jump(PLY_JUMP_FWD);
			}
			else if(UI_RECADOSRCSEL_ITEM == tUI_RecPlayListItem)
			{
				if(UI_RECPLAY_MULTIVIEW == tUI_RecPlayAct.ubPlayMode)
					UI_DrawRecordPlayAudioSource();
			}
			return;
		case EXIT_ARROW:
			tUI_RecPlayAct.tPlaySts = UI_RECFILE_STOP;
			KNL_VideoPlayStop();
			tRecPlayOsdImgInfo[0].uwXStart = 0;
			tRecPlayOsdImgInfo[0].uwYStart = 500;
			tRecPlayOsdImgInfo[0].uwHSize  = uwOSD_GetHSize();
			tRecPlayOsdImgInfo[0].uwVSize  = 100;
			OSD_EraserImg1(&tRecPlayOsdImgInfo[0]);
			tUI_RecPlaySts      = UI_RECFILE_PLAY;
			tUI_RecPlayListItem = UI_RECPLAYPAUSE_ITEM;
			uwRecPlayListImgIdx[UI_RECPLAYPAUSE_ITEM] = OSD2IMG_REC_PAUSENOR_ICON;
#if APP_FS_FILE_LIST_STYLE
			if(KNL_ThmShowInfo.ubEnFlg==0)
			{
				OSD_Weight(OSD_WEIGHT_8DIV8);
				tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_SUBRECFILEMENU, 1, &tRecPlayOsdImgInfo[0]);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_SUBMENUICON, 1, &tRecPlayOsdImgInfo[1]);
				tOSD_Img1(&tRecPlayOsdImgInfo[0], OSD_QUEUE);
				tOSD_Img2(&tRecPlayOsdImgInfo[1], OSD_UPDATE);
			}
			else if(KNL_ThmShowInfo.ubEnFlg==1)
			{
				KNL_ROLE CamRole = KNL_STA1;
				KNL_SetRecordFunc(KNL_RECORDFUNC_DISABLE);
				KNL_SetDispSrc(KNL_DISP_LOCATION1, KNL_SRC_1_MAIN);
				VDO_SwitchDisplayType(KNL_DISP_SINGLE, &CamRole);
			}
#else			
			OSD_Weight(OSD_WEIGHT_8DIV8);
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_SUBRECFILEMENU, 1, &tRecPlayOsdImgInfo[0]);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_SUBMENUICON, 1, &tRecPlayOsdImgInfo[1]);
			tOSD_Img1(&tRecPlayOsdImgInfo[0], OSD_QUEUE);
			tOSD_Img2(&tRecPlayOsdImgInfo[1], OSD_UPDATE);
#endif
			UI_DrawRecordFileMenu();
			return;
		case DOWN_ARROW:
			if(UI_RECFILE_PLAY != tUI_RecPlayAct.tPlaySts)
			{
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC_PLAYHL_ICON, 1, &tRecPlayOsdImgInfo[0]);
				if(UI_RECPLAYPAUSE_ITEM != tUI_RecPlayListItem)
				{
					tPrevRecListItem = tUI_RecPlayListItem;
					tUI_RecPlayListItem = UI_RECPLAYPAUSE_ITEM;
					uwRecPlayListImgIdx[UI_RECPLAYPAUSE_ITEM] = OSD2IMG_REC_PLAYNOR_ICON;
					tOSD_Img2(&tRecPlayOsdImgInfo[0], OSD_QUEUE);
					break;
				}
				else
					tOSD_Img2(&tRecPlayOsdImgInfo[0], OSD_UPDATE);
			}
		default:
			return;
	}
	UI_DrawHLandNormalIcon(uwRecPlayListImgIdx[tPrevRecListItem], (uwRecPlayListImgIdx[tUI_RecPlayListItem] + UI_ICON_HIGHLIGHT));
}
//------------------------------------------------------------------------------
void UI_RecordPlayAdoSrcSelection(UI_ArrowKey_t tArrowKey)
{
	UI_CamNum_t tPreRecAdoCamNum = tUI_RecPlayAct.tAdoPlayCam;
	uint16_t uwXOffset = (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?150:0;
	uint16_t uwXItemOffset = 142;
	OSD_IMG_INFO tOsdImgInfo;
	uint8_t ubCamNum;

	tPreRecAdoCamNum = tUI_RecPlayAct.tAdoPlayCam;
	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(CAM1 == tUI_RecPlayAct.tAdoPlayCam)
				return;
			for(ubCamNum = tUI_RecPlayAct.tAdoPlayCam; ubCamNum > CAM1; ubCamNum--)
			{
				if(NO_CAM != tUI_RecPlayAct.tVdoPlayCam[ubCamNum - 1])
				{
					tUI_RecPlayAct.tAdoPlayCam = (UI_CamNum_t)(ubCamNum - 1);
					break;
				}
				if((ubCamNum - 1) == CAM1)
					return;
			}
			break;
		case RIGHT_ARROW:
			if((tUI_RecPlayAct.tAdoPlayCam + 1) >= tUI_CuSetting.ubTotalCamNum)
				return;
			for(ubCamNum = (tUI_RecPlayAct.tAdoPlayCam + 1); ubCamNum < tUI_CuSetting.ubTotalCamNum; ubCamNum++)
			{
				if(NO_CAM != tUI_RecPlayAct.tVdoPlayCam[ubCamNum])
				{
					tUI_RecPlayAct.tAdoPlayCam = (UI_CamNum_t)ubCamNum;
					break;
				}
			}
			if(ubCamNum == tUI_CuSetting.ubTotalCamNum)
				return;
			break;
		case ENTER_ARROW:
			ubPLY_AdoChannelSet(tUI_RecPlayAct.tAdoPlayCam);
		case EXIT_ARROW:
			tOsdImgInfo.uwXStart  = 223;
			tOsdImgInfo.uwYStart  = 100;
			tOsdImgInfo.uwHSize   = 590;
			tOsdImgInfo.uwVSize   = 180;
			OSD_EraserImg2(&tOsdImgInfo);
			tUI_State = UI_RECPLAYLIST_STATE;
			return;
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMNOR_ICON, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart += ((tPreRecAdoCamNum*93) + uwXOffset + uwXItemOffset);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SELCAMHL_ICON, 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart += ((tUI_RecPlayAct.tAdoPlayCam*93) + uwXOffset + uwXItemOffset);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_SearchRecordFile(uint16_t uwRecFolderIndex)
{
	uint16_t uwLdState = UI_SEARCH_RECFILES;

	uwRecFolderIndex = uwRecFolderIndex;
	UI_SetLdDispStatus(UI_OSDLDDISP_ON);
	osMessagePut(osUI_OsdLdDispQueue, &uwLdState, 0);
	osDelay(200);
	tUI_RecFilesInfo.uwTotalRecFileNum = uwKNL_GetSortingFiles(uwRecFolderIndex, SORT_BY_TIME_DESCENDING, tUI_RecFilesInfo.tRecFilesInfo);
	UI_SetLdDispStatus(UI_OSDLDDISP_OFF);
	osDelay(350);
}
//------------------------------------------------------------------------------
void UI_ListRecFileInfo(uint16_t uwStartFileIdx, uint16_t uwEndFileIdx, OSD_UPDATE_TYP tUpdateMode)
{
	UI_RecImgColor_t tRecCamColor[] = {[CAM1] = UI_RECIMG_COLOR1,
									   [CAM2] = UI_RECIMG_COLOR2,
									   [CAM3] = UI_RECIMG_COLOR3,
									   [CAM4] = UI_RECIMG_COLOR4,}, tRecColor;
	UI_CamNum_t tRecSelCamNum;
	KNL_ROLE tRecRoleNum;
#if !APP_FS_FILE_LIST_STYLE
	OSD_IMG_INFO tAsteriskOsdImgInfo;
#endif
	uint16_t uwIdx;
	uint8_t ubRecGrpLNum, ubRecGrpRNum, ubGrpFlag = FALSE;
	int iGrpRIdx = 1;
    char cRecFileName[32];
#if !APP_FS_FILE_LIST_STYLE
	char cRecFileCreated[20];
#endif

	for(uwIdx = uwStartFileIdx; uwIdx < uwEndFileIdx; uwIdx++)
	{
		ubRecGrpLNum = tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.uwGroupIdx;
		iGrpRIdx     = uwIdx + ((uwIdx)?-1:1);
		ubRecGrpRNum = tUI_RecFilesInfo.tRecFilesInfo[iGrpRIdx].HidnFileInfo.uwGroupIdx;
		ubGrpFlag	 = (ubRecGrpLNum == ubRecGrpRNum)?TRUE:FALSE;
		if((uwIdx) && (FALSE == ubGrpFlag))
		{
			ubRecGrpRNum = tUI_RecFilesInfo.tRecFilesInfo[uwIdx + 1].HidnFileInfo.uwGroupIdx;
			ubGrpFlag	 = (ubRecGrpLNum == ubRecGrpRNum)?TRUE:FALSE;
		}
		tRecRoleNum = VDO_KNLSrcNumMap2KNLRoleNum((KNL_SRC)tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.SrcNum);
		if(KNL_NONE == tRecRoleNum)
		{
			printd(DBG_ErrorLvl, "Get kernel role info Err!\n");
			tRecRoleNum = KNL_STA1;
		}
		APP_KNLRoleMap2CamNum(tRecRoleNum, tRecSelCamNum);
		tRecColor = (TRUE == ubGrpFlag)?UI_RECIMG_COLOR5:tRecCamColor[tRecSelCamNum];
		UI_SetRecImgColor(tRecColor);
		memset(cRecFileName, 0, sizeof(cRecFileName));
		snprintf(cRecFileName, sizeof(cRecFileName), "%s.%s", tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.FileName.chName, tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.FileName.chExt);
		cRecFileName[(tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.FileName.ubLen + 4)] = 0;
#if APP_FS_FILE_LIST_STYLE
		if( memcmp(tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.FileName.chExt, "MP4", 3)==0 )
		{
			KNL_SRC tVDO_KNLSrcNum;
			uint8_t ubDataPathSetupFlg = 0;
			
			KNL_ThmShowInfo.uwHSize_Now = tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.SubHidnInfo.uwRes_HSize;
			KNL_ThmShowInfo.uwVSize_Now = tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.SubHidnInfo.uwRes_VSize;
			
			if(KNL_ThmShowInfo.ubVdoDataPathSetUpFirstFlg==0)
			{
				KNL_ThmShowInfo.ubVdoDataPathSetUpFirstFlg = 1;
				ubDataPathSetupFlg = 1;
			}
			else if(KNL_ThmShowInfo.ubVdoDataPathSetUpFirstFlg==1)
			{
				if(!( KNL_ThmShowInfo.uwHSize_Now==KNL_ThmShowInfo.uwHSize_Pre && 
					  KNL_ThmShowInfo.uwVSize_Now==KNL_ThmShowInfo.uwVSize_Pre ))
				{
					ubDataPathSetupFlg = 1;
				}
			}
			
			if(ubDataPathSetupFlg)
			{
				VDO_Stop();
				KNL_VdoPathReset();
				tVDO_KNLSrcNum = VDO_GetSourceNumber(KNL_MAIN_PATH, KNL_STA1);
				KNL_SetVdoResolution(tVDO_KNLSrcNum, KNL_ThmShowInfo.uwHSize_Now, KNL_ThmShowInfo.uwVSize_Now);
				VDO_DataPathSetup(KNL_STA1, VDO_MAIN_SRC);
				KNL_ImageDecodeSetup(tVDO_KNLSrcNum);
				KNL_VdoStart(tVDO_KNLSrcNum);
				
				KNL_ThmShowInfo.uwHSize_Pre = KNL_ThmShowInfo.uwHSize_Now;
				KNL_ThmShowInfo.uwVSize_Pre = KNL_ThmShowInfo.uwVSize_Now;
			}
		}
		KNL_ShowingThm(uwIdx%REC_FILE_LIST_MAXNUM, &tUI_RecFilesInfo.tRecFilesInfo[uwIdx]);
#else		
		OSD_ImagePrintf(OSD_IMG_ROTATION_0, 103, (150 + ((uwIdx % REC_FILE_LIST_MAXNUM) * 40)), tUI_RecOsdImgInfo, OSD_QUEUE, cRecFileName);
#if (APP_PHOTO_STORE_SEL == APP_FS_MEDIA_TYPE_SF)
		ubGrpFlag = FALSE;
#endif
		if(TRUE == ubGrpFlag)
		{
			char cListGrp[9];

			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_C5_ASTERISK, 1, &tAsteriskOsdImgInfo);
			tAsteriskOsdImgInfo.uwXStart = 745;
			tAsteriskOsdImgInfo.uwYStart = 150 + ((uwIdx % REC_FILE_LIST_MAXNUM) * 40);			
			tOSD_Img2(&tAsteriskOsdImgInfo, OSD_QUEUE);
			snprintf(cListGrp, sizeof(cListGrp), "Grp%d", tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.uwGroupIdx);
			OSD_ImagePrintf(OSD_IMG_ROTATION_0, 765, (150 + ((uwIdx % REC_FILE_LIST_MAXNUM) * 40)), tUI_RecOsdImgInfo, OSD_QUEUE, cListGrp);
		}
		memset(cRecFileCreated, 0, sizeof(cRecFileCreated));
		snprintf(cRecFileCreated, sizeof(cRecFileCreated), "%02d-%02d-%02d %02d:%02d", tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.uwYear, tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubMonth, tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubDay,
																					   tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubHour, tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubMin);
		OSD_ImagePrintf(OSD_IMG_ROTATION_0, 415, (150 + ((uwIdx % REC_FILE_LIST_MAXNUM) * 40)), tUI_RecOsdImgInfo, ((uwIdx + 1) == uwEndFileIdx)?tUpdateMode:OSD_QUEUE, cRecFileCreated);
#endif
	}
}
//------------------------------------------------------------------------------
#if APP_FS_FILE_LIST_STYLE
void UI_RecordFileThmShowXYSetting(uint8_t ubOpIdx, OSD_IMG_INFO *Info)
{
	Info->uwXStart += ((ubOpIdx%3)*(tUI_RecFilesInfo.tRecFilesInfo[ubOpIdx].HidnFileInfo.FileName.ubLen+4)*25);
	Info->uwYStart += (ubOpIdx/3)*150;
}
void UI_DrawFileTime(uint16_t uwIdx)
{
	char cRecFileCreated[60];
	memset(cRecFileCreated, 0, sizeof(cRecFileCreated));
	UI_SetRecImgColor(UI_RECIMG_COLOR5);
	snprintf(cRecFileCreated, sizeof(cRecFileCreated), "%s.%s  %02d.%02d.%04d  %02d:%02d:%02d", 
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.FileName.chName,
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.FileName.chExt,
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubMonth, 
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubDay,
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.uwYear, 
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubHour, 
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubMin, 
		tUI_RecFilesInfo.tRecFilesInfo[uwIdx].HidnFileInfo.CreTime.ubSec);
	OSD_ImagePrintf(OSD_IMG_ROTATION_0, 10, 520, tUI_RecOsdImgInfo, OSD_UPDATE, cRecFileCreated);
}
void UI_DrawFileIdx(uint16_t uwIdx)
{
	char cRecFileNum[10];
	memset(cRecFileNum, 0, sizeof(cRecFileNum));
	UI_SetRecImgColor(UI_RECIMG_COLOR5);
	snprintf(cRecFileNum, sizeof(cRecFileNum), "%04d-%04d",uwIdx+1, tUI_RecFilesInfo.uwTotalRecFileNum);
	OSD_ImagePrintf(OSD_IMG_ROTATION_0, 705, 520, tUI_RecOsdImgInfo, OSD_UPDATE, cRecFileNum);
}
#endif
//------------------------------------------------------------------------------
void UI_DrawRecordFileMenu(void)
{
	OSD_IMG_INFO tOsdImgInfo[9];
	uint16_t uwFileStartIdx = 0, uwFileEndIdx = 0;
#if !APP_FS_FILE_LIST_STYLE
	uint8_t ubIdx;
#endif

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_CAM1, 9, &tOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	UI_SearchRecordFile(tUI_RecFoldersInfo.uwRecFolderSelIdx);
#if !APP_FS_FILE_LIST_STYLE
	for(ubIdx = 0; ubIdx < 8; ubIdx++)
		tOSD_Img2(&tOsdImgInfo[ubIdx], ((!tUI_RecFilesInfo.uwTotalRecFileNum) && (ubIdx == 7))?OSD_UPDATE:OSD_QUEUE);
#endif
	if(tUI_RecFilesInfo.uwTotalRecFileNum)
	{
		uwFileStartIdx = (tUI_RecFilesInfo.uwRecFileSelIdx / REC_FILE_LIST_MAXNUM) * REC_FILE_LIST_MAXNUM;
		uwFileEndIdx   = tUI_RecFilesInfo.uwTotalRecFileNum - uwFileStartIdx;
		uwFileEndIdx   = (uwFileEndIdx < REC_FILE_LIST_MAXNUM)?tUI_RecFilesInfo.uwTotalRecFileNum:(uwFileStartIdx + REC_FILE_LIST_MAXNUM);
#if APP_FS_FILE_LIST_STYLE
		tOsdImgInfo[8].uwYStart = 75;
		UI_RecordFileThmShowXYSetting(tUI_RecFilesInfo.uwRecFileSelIdx%REC_FILE_LIST_MAXNUM, &tOsdImgInfo[8]);
		tOSD_Img2(&tOsdImgInfo[8], OSD_QUEUE);
		
		KNL_ThmShowInfo.ubLcdDispAddrKeepFlg = 0;
		KNL_ThmShowInfo.ubVdoDataPathSetUpFirstFlg = 0;
		
		KNL_SetRecordFunc(KNL_RECORDFUNC_DISABLE);
		
		KNL_FillWhiteOnLcd(1280, 720);
#else		
		tOsdImgInfo[8].uwYStart += ((tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM) * 40);
		tOSD_Img2(&tOsdImgInfo[8], OSD_QUEUE);
#endif
		UI_ListRecFileInfo(uwFileStartIdx, uwFileEndIdx, OSD_UPDATE);
#if APP_FS_FILE_LIST_STYLE
		UI_DrawFileTime(tUI_RecFilesInfo.uwRecFileSelIdx);
		UI_DrawFileIdx(tUI_RecFilesInfo.uwRecFileSelIdx);
#endif
	}
#if APP_FS_FILE_LIST_STYLE
	else
	{
	    KNL_ThmShowInfo.ubLcdDispAddrKeepFlg = 0;
		KNL_ThmShowInfo.ubVdoDataPathSetUpFirstFlg = 0;
		KNL_SetRecordFunc(KNL_RECORDFUNC_DISABLE);
		KNL_LcdDisplaySetting();
		if(KNL_ThmShowInfo.ubLcdDispAddrKeepFlg==0)
		{
			KNL_ThmShowInfo.ubLcdDispAddrKeepFlg = 1;
			KNL_ThmShowInfo.ulLcdDispCurAddr = ulKNL_GetLcdDispAddr(KNL_SRC_1_MAIN);
			KNL_ThmShowInfo.ulLcdDispKeepAddr = KNL_ThmShowInfo.ulLcdDispCurAddr;
		}
		else if(KNL_ThmShowInfo.ubLcdDispAddrKeepFlg==1)
		{
			KNL_ThmShowInfo.ulLcdDispCurAddr = KNL_ThmShowInfo.ulLcdDispKeepAddr;
		}
		KNL_FillWhiteOnLcd(1280, 720);
		KNL_ActiveLcdDispBuf(KNL_SRC_1_MAIN);
	}
#endif
	tUI_State = UI_RECFILES_SEL_STATE;
}
//------------------------------------------------------------------------------
void UI_RecordFileSelection(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tFileSelOsdImgInfo[3];
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t ubUI_RecFileIdx, ubUI_PrevRecFileIdx = 0;
	static uint8_t ubUI_RecFileDelFlag = FALSE;
	uint8_t ubUI_RecFileDelRdy = FALSE;
	KNL_RecordAct_t tUI_PlayAct = {KNL_RECORDFUNC_DISABLE, NULL,};

	if((!tUI_RecFilesInfo.uwTotalRecFileNum) && (EXIT_ARROW != tArrowKey))
		return;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FILE_FILESELECT, 3, &tFileSelOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
#if APP_FS_FILE_LIST_STYLE
    tFileSelOsdImgInfo[0].uwYStart = tFileSelOsdImgInfo[1].uwYStart = tFileSelOsdImgInfo[2].uwYStart = 75;
#endif
	switch(tArrowKey)
	{
		case RIGHT_ARROW:
			if(FALSE == ubUI_RecFileDelFlag)
				return;
#if APP_FS_FILE_LIST_STYLE
            UI_RecordFileThmShowXYSetting(tUI_RecFilesInfo.uwRecFileSelIdx%REC_FILE_LIST_MAXNUM, &tFileSelOsdImgInfo[0]);
#else
			tFileSelOsdImgInfo[0].uwYStart += ((tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM) * 40);
#endif
			tOSD_Img2(&tFileSelOsdImgInfo[0], OSD_UPDATE);
			ubUI_RecFileDelFlag = FALSE;
			return;
		case LEFT_ARROW:
			if(FALSE == ubUI_RecFileDelFlag)
			{
#if APP_FS_FILE_LIST_STYLE
				UI_RecordFileThmShowXYSetting(tUI_RecFilesInfo.uwRecFileSelIdx%REC_FILE_LIST_MAXNUM, &tFileSelOsdImgInfo[2]);
#else			
				tFileSelOsdImgInfo[2].uwYStart += ((tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM) * 40);
#endif
				tOSD_Img2(&tFileSelOsdImgInfo[2], OSD_UPDATE);
			}
			ubUI_RecFileDelFlag = TRUE;
			return;
		case UP_ARROW:
			ubUI_RecFileDelFlag = FALSE;
			if(!tUI_RecFilesInfo.uwRecFileSelIdx)
				return;
			ubUI_PrevRecFileIdx = (tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM);
			ubUI_RecFileIdx		= (--tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM);
			break;
		case DOWN_ARROW:
			ubUI_RecFileDelFlag = FALSE;
			if((tUI_RecFilesInfo.uwRecFileSelIdx + 1) >= tUI_RecFilesInfo.uwTotalRecFileNum)
				return;
			ubUI_PrevRecFileIdx = (tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM);
			ubUI_RecFileIdx		= (++tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM);
			break;
		case ENTER_ARROW:
			if(TRUE == ubUI_RecFileDelFlag)
			{
				//! Delete Record File
				ubUI_RecFileDelRdy = UI_DeleteRecordFile(tUI_RecFilesInfo.uwRecFileSelIdx);
			}
			else
			{
				UI_PlayRecordFile(tUI_RecFilesInfo.uwRecFileSelIdx);
				return;
			}
		case EXIT_ARROW:
#if !APP_FS_FILE_LIST_STYLE
			tOsdImgInfo.uwXStart = 50;
			tOsdImgInfo.uwYStart = 108;
			tOsdImgInfo.uwHSize  = 892;
			tOsdImgInfo.uwVSize  = 445;
#else
			tOsdImgInfo.uwHSize  = 1280;
			tOsdImgInfo.uwVSize  = 720;
			tOsdImgInfo.uwXStart = 0;
			tOsdImgInfo.uwYStart = 0;
#endif
			OSD_EraserImg2(&tOsdImgInfo);
			ubUI_RecFileDelFlag = FALSE;
			if(TRUE == ubUI_RecFileDelRdy)
			{
                if(tUI_RecFilesInfo.uwRecFileSelIdx)
                {    
                    ubUI_PrevRecFileIdx = (tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM);
                    ubUI_RecFileIdx		= (--tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM);
                }
				UI_DrawRecordFileMenu();
				return;
			}
#if APP_FS_FILE_LIST_STYLE
            KNL_ThmShowInfo.ubEnFlg = 0;
#endif
			KNL_RevertDisplayMode();
            if(tKNL_GetRecordFunc() != KNL_RECORDFUNC_LOOP && tKNL_GetRecordFunc() != KNL_RECORDFUNC_MANU)
            {
    			tUI_PlayAct.tRecordFunc = KNL_RECORDFUNC_DISABLE;
                tUI_PlayAct.pRecordStsNtyCb = NULL;
    			tKNL_ExecRecordFunc(tUI_PlayAct);
            }
			tUI_RecFoldersInfo.uwRecFolderSelIdx = 0;
			tUI_RecFilesInfo.uwRecFileSelIdx = 0;
			tOsdImgInfo.uwXStart = 180;
			tOsdImgInfo.uwYStart = 58;
			tOsdImgInfo.uwHSize  = 703;
			tOsdImgInfo.uwVSize  = 40;
			OSD_EraserImg2(&tOsdImgInfo);
#if APP_FS_FILE_LIST_STYLE
			KNL_ThmShowInfo.ubInFldListFlg = 1;
#endif
			UI_DrawDCIMFolderMenu();
			tUI_CuSetting.IconSts.ubShowLostLogoFlag = FALSE;
			
            if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode ))
    		    UI_VideoRecordingExec(UI_REC_START);
			return;
		default:
			return;
	}
	if((((!(tUI_RecFilesInfo.uwRecFileSelIdx % REC_FILE_LIST_MAXNUM)) && (tUI_RecFilesInfo.uwRecFileSelIdx) && (ubUI_PrevRecFileIdx == REC_FILE_LIST_MAXNUM - 1))) ||
	   ((ubUI_PrevRecFileIdx == 0) && (ubUI_RecFileIdx == REC_FILE_LIST_MAXNUM - 1)))
	{
		uint16_t uwFileStartIdx = 0, uwFileEndIdx = 0;
#if !APP_FS_FILE_LIST_STYLE
		tOsdImgInfo.uwXStart = 50;
		tOsdImgInfo.uwYStart = 150;
		tOsdImgInfo.uwHSize  = 892;
		tOsdImgInfo.uwVSize  = 435;
		OSD_EraserImg2(&tOsdImgInfo);
#else
		tOsdImgInfo.uwXStart = 0;
		tOsdImgInfo.uwYStart = 0;
		tOsdImgInfo.uwHSize  = 1280;
		tOsdImgInfo.uwVSize  = 720;
		OSD_EraserImg2(&tOsdImgInfo);
		
		KNL_FillWhiteOnLcd(1280, 720);
#endif
		if(DOWN_ARROW == tArrowKey)
		{
			uwFileStartIdx = tUI_RecFilesInfo.uwRecFileSelIdx;
			uwFileEndIdx   = tUI_RecFilesInfo.uwTotalRecFileNum - tUI_RecFilesInfo.uwRecFileSelIdx;
			uwFileEndIdx   = (uwFileEndIdx < REC_FILE_LIST_MAXNUM)?tUI_RecFilesInfo.uwTotalRecFileNum:(uwFileStartIdx + REC_FILE_LIST_MAXNUM);
		}
		else
		{
			uwFileStartIdx = (tUI_RecFilesInfo.uwRecFileSelIdx / REC_FILE_LIST_MAXNUM) * REC_FILE_LIST_MAXNUM;
			uwFileEndIdx   = tUI_RecFilesInfo.uwRecFileSelIdx + 1;
		}
		UI_ListRecFileInfo(uwFileStartIdx, uwFileEndIdx, OSD_QUEUE);
	}
#if APP_FS_FILE_LIST_STYLE
	UI_RecordFileThmShowXYSetting(ubUI_RecFileIdx, &tFileSelOsdImgInfo[0]); 
    UI_RecordFileThmShowXYSetting(ubUI_PrevRecFileIdx, &tFileSelOsdImgInfo[1]);
#else
	tFileSelOsdImgInfo[0].uwYStart += (ubUI_RecFileIdx * 40);
	tFileSelOsdImgInfo[1].uwYStart += (ubUI_PrevRecFileIdx * 40);
#endif
	tOSD_Img2(&tFileSelOsdImgInfo[0], OSD_QUEUE);
	tOSD_Img2(&tFileSelOsdImgInfo[1], OSD_UPDATE);
#if APP_FS_FILE_LIST_STYLE
	UI_DrawFileTime(tUI_RecFilesInfo.uwRecFileSelIdx);
	UI_DrawFileIdx(tUI_RecFilesInfo.uwRecFileSelIdx);
#endif
}
//------------------------------------------------------------------------------
void UI_RecordSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	UI_MenuAct_t tMenuAct;

	if(tUI_State == UI_MAINMENU_STATE)
	{
		//! Draw Record sub menu page
		//! Check Select Camera number
		UI_DrawSubMenuPage(RECORD_ITEM);
		return;
	}
	tMenuAct = UI_KeyEventMap2SubMenuInfo(&tArrowKey, &tUI_SubMenuItem[RECORD_ITEM]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
		{
			uint16_t uwSubMenuItemOsdImg[RECITEM_MAX] = {OSD2IMG_REC1MODENOR_ITEM, OSD2IMG_REC1TIMENOR_ITEM, OSD2IMG_SDFNOR_ITEM};
			uint8_t ubSubMenuItemPreIdx = tUI_SubMenuItem[RECORD_ITEM].tSubMenuInfo.ubItemPreIdx;
			uint8_t ubSubMenuItemIdx = tUI_SubMenuItem[RECORD_ITEM].tSubMenuInfo.ubItemIdx;
			OSD_IMG_INFO tOsdImgInfo[2];

			UI_DrawHLandNormalIcon(uwSubMenuItemOsdImg[ubSubMenuItemPreIdx], (uwSubMenuItemOsdImg[ubSubMenuItemIdx] + UI_ICON_HIGHLIGHT));
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC1OPTMARKNOR_ICON, 2, &tOsdImgInfo[0]);
			if(ubSubMenuItemPreIdx != SDCARD_ITEM)
			{
				tOsdImgInfo[0].uwYStart += (ubSubMenuItemPreIdx * 70);
				tOSD_Img2(&tOsdImgInfo[0], (ubSubMenuItemIdx == SDCARD_ITEM)?OSD_UPDATE:OSD_QUEUE);
			}
			if(ubSubMenuItemIdx == SDCARD_ITEM)
				break;
			tOsdImgInfo[1].uwYStart += (ubSubMenuItemIdx * 70);
			tOSD_Img2(&tOsdImgInfo[1], OSD_UPDATE);
			break;
		}
		case DRAW_MENUPAGE:
		{
			OSD_IMG_INFO tOsdImgInfo;
			uint8_t ubSubMenuItemIdx = tUI_SubMenuItem[RECORD_ITEM].tSubMenuInfo.ubItemIdx;
			uint16_t uwOptMarkOffset = 0;
			uint8_t ubImgIdx;

			//! Draw sub sub menu page
			if(ubSubMenuItemIdx == RECMODE_ITEM)
			{
				uint16_t uwSubSubMenuItemOsdImg[REC_RECMODE_MAX] = {OSD2IMG_REC1LOOPNOR_ICON, OSD2IMG_REC1MANUNOR_ICON, OSD2IMG_REC1TRIGNOR_ICON, OSD2IMG_REC1OFFNOR_ICON};
				

				uwSubSubMenuItemOsdImg[tUI_CuSetting.RecInfo.tREC_Mode] += UI_ICON_HIGHLIGHT;
				tOsdImgInfo.uwXStart = 625;
				tOsdImgInfo.uwYStart = 158;
				tOsdImgInfo.uwHSize  = 230;
				tOsdImgInfo.uwVSize  = 310;
				OSD_EraserImg2(&tOsdImgInfo);
				for(ubImgIdx = 0; ubImgIdx < REC_RECMODE_MAX; ubImgIdx++)
				{
					tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuItemOsdImg[ubImgIdx], 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				}
			}
			else if(ubSubMenuItemIdx == RECTIME_ITEM)
			{
				uint16_t uwSubSubMenuItemOsdImg[RECTIME_MAX] = {OSD2IMG_REC1RT1MINNOR_ICON, OSD2IMG_REC1RT3MINNOR_ICON,
																OSD2IMG_REC1RT5MINNOR_ICON};
				uwSubSubMenuItemOsdImg[tUI_CuSetting.RecInfo.tREC_Time] += UI_ICON_HIGHLIGHT;
				tOsdImgInfo.uwXStart = 625;
				tOsdImgInfo.uwYStart = 228;
				tOsdImgInfo.uwHSize  = 230;
				tOsdImgInfo.uwVSize  = 250;
				OSD_EraserImg2(&tOsdImgInfo);
				for(ubImgIdx = 0; ubImgIdx < RECTIME_MAX; ubImgIdx++)
				{
					tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuItemOsdImg[ubImgIdx], 1, &tOsdImgInfo);
					tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
				}
				uwOptMarkOffset = 70;
			}
			else if(ubSubMenuItemIdx == SDCARD_ITEM)
			{
				OSD_IMG_INFO tSdfOsdImgInfo[6];

				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SDFBG_ICON, 6, &tSdfOsdImgInfo);
				tOSD_Img2(&tSdfOsdImgInfo[0], OSD_QUEUE);
				tOSD_Img2(&tSdfOsdImgInfo[2], OSD_QUEUE);
				tOSD_Img2(&tSdfOsdImgInfo[3], OSD_UPDATE);
				tUI_SdCardSts = UI_SD_CFM;
				tUI_State = UI_SDCARDFMT_STATE;
				break;				
			}
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC1OPTMARKHL_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwYStart += uwOptMarkOffset;
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			tUI_State = UI_SUBSUBMENU_STATE;
			break;
		}
		case EXIT_MENUFUNC:
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_RecordUpdateSubSubMenuItemIndex(UI_RecSubSubMenuItem_t *ptSubSubMenuItem, UI_RecordSubMenuItemList_t *tSubMenuItem, uint8_t *Update_Flag)
{
	switch(*tSubMenuItem)
	{
		case RECMODE_ITEM:
			ptSubSubMenuItem->tRecordS[*tSubMenuItem].tSubMenuInfo.ubItemIdx = tUI_CuSetting.RecInfo.tREC_Mode;
			break;
		case RECTIME_ITEM:
			ptSubSubMenuItem->tRecordS[*tSubMenuItem].tSubMenuInfo.ubItemIdx = tUI_CuSetting.RecInfo.tREC_Time;
			break;
		default:
			return;
	}
	*Update_Flag = TRUE;
}
//------------------------------------------------------------------------------
void UI_RecordDrawSubSubMenuItem(UI_RecSubSubMenuItem_t *ptSubSubMenuItem, UI_RecordSubMenuItemList_t *tSubMenuItem)
{
	uint8_t ubSubSubMenuItemPreIdx = ptSubSubMenuItem->tRecordS[*tSubMenuItem].tSubMenuInfo.ubItemPreIdx;
	uint8_t ubSubSubMenuItemIdx = ptSubSubMenuItem->tRecordS[*tSubMenuItem].tSubMenuInfo.ubItemIdx;
	switch(*tSubMenuItem)
	{
		case RECMODE_ITEM:
		{
			uint16_t uwSubSubMenuItemOsdImg[REC_RECMODE_MAX] = {OSD2IMG_REC1LOOPNOR_ICON, OSD2IMG_REC1MANUNOR_ICON, OSD2IMG_REC1TRIGNOR_ICON, OSD2IMG_REC1OFFNOR_ICON};
			UI_DrawHLandNormalIcon(uwSubSubMenuItemOsdImg[ubSubSubMenuItemPreIdx], (uwSubSubMenuItemOsdImg[ubSubSubMenuItemIdx]+UI_ICON_HIGHLIGHT));
			break;
		}
		case RECTIME_ITEM:
		{
			uint16_t uwSubSubMenuItemOsdImg[RECTIME_MAX] = {OSD2IMG_REC1RT1MINNOR_ICON, OSD2IMG_REC1RT3MINNOR_ICON,
															OSD2IMG_REC1RT5MINNOR_ICON};
			UI_DrawHLandNormalIcon(uwSubSubMenuItemOsdImg[ubSubSubMenuItemPreIdx], (uwSubSubMenuItemOsdImg[ubSubSubMenuItemIdx]+UI_ICON_HIGHLIGHT));
			break;
		}
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_RecordSDFSubSubMenu(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwSdfSelImgIdx[2] = {OSD2IMG_SDFNONOR_ICON, OSD2IMG_SDFYESNOR_ICON};
	static uint8_t ubUI_SdfSel = FALSE;
	uint8_t ubPrevSdfSel;
	FS_FMT_STATUS tSDF_Ret = FORMAT_FAIL;

	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(TRUE == ubUI_SdfSel)
				return;
			ubPrevSdfSel = ubUI_SdfSel;
			ubUI_SdfSel = TRUE;
			break;
		case RIGHT_ARROW:
			if(FALSE == ubUI_SdfSel)
				return;
			ubPrevSdfSel = ubUI_SdfSel;
			ubUI_SdfSel = FALSE;
			break;
		case ENTER_ARROW:
			if(TRUE == ubUI_SdfSel)
            {
				if(UI_REC_START == tUI_RecPlayAct.tRecAct)
					UI_VideoRecordingExec(UI_REC_STOP);
            }
		case EXIT_ARROW:
			tOsdImgInfo.uwXStart = 336;
			tOsdImgInfo.uwYStart = 353;
			tOsdImgInfo.uwHSize  = 288;
			tOsdImgInfo.uwVSize  = 168;
			OSD_EraserImg2(&tOsdImgInfo);
			if((ENTER_ARROW == tArrowKey) && (TRUE == ubUI_SdfSel))
			{
				OSD_IMG_INFO tSdfOsdImgInfo[3];
				UI_FuncExecMsg_t tWorkAct;
				uint8_t ubSdFmtRet;

				tWorkAct.uwFunc = UI_SDCARDFMT_ACT;
				osMessagePut(osUI_FuncsExecQue, &tWorkAct, 0);
				osMessageGet(osUI_FuncsFinExecQue, &ubSdFmtRet, osWaitForever);
				tSDF_Ret = (rUI_SUCCESS == ubSdFmtRet)?FORMAT_OK:FORMAT_FAIL;
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SDFRET_BG, 3, &tSdfOsdImgInfo);
				tOSD_Img2(&tSdfOsdImgInfo[0], OSD_QUEUE);
				tOSD_Img2(&tSdfOsdImgInfo[1+tSDF_Ret], OSD_UPDATE);
				osDelay(1000);
				OSD_EraserImg2(&tOsdImgInfo);
			}
			ubUI_SdfSel = FALSE;
			tUI_State 	= UI_SUBMENU_STATE;
			return;
		default:
			return;
	}
	UI_DrawHLandNormalIcon(uwSdfSelImgIdx[ubPrevSdfSel], (uwSdfSelImgIdx[ubUI_SdfSel]+UI_ICON_HIGHLIGHT));
}
//------------------------------------------------------------------------------
void UI_RecordSubSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	static UI_RecSubSubMenuItem_t tRecSubSubMenuItem = 
	{
		{
		   { 0, REC_RECMODE_MAX },{ 0, RECTIME_MAX }, { 0, 2 }
		},
	};
	static uint8_t ubUI_RecStsUpdateFlag = FALSE;
	UI_RecordSubMenuItemList_t tSubMenuItem = (UI_RecordSubMenuItemList_t)tUI_SubMenuItem[RECORD_ITEM].tSubMenuInfo.ubItemIdx;
	UI_MenuAct_t tMenuAct;

	if(FALSE == ubUI_RecStsUpdateFlag)
		UI_RecordUpdateSubSubMenuItemIndex(&tRecSubSubMenuItem, &tSubMenuItem, &ubUI_RecStsUpdateFlag);
	tMenuAct = UI_KeyEventMap2SubSubMenuInfo(&tArrowKey, &tRecSubSubMenuItem.tRecordS[tSubMenuItem]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
			UI_RecordDrawSubSubMenuItem(&tRecSubSubMenuItem, &tSubMenuItem);
			break;
		case EXECUTE_MENUFUNC:
		{
			uint8_t *pUI_Mode = (tSubMenuItem == RECMODE_ITEM)?(uint8_t *)&tUI_CuSetting.RecInfo.tREC_Mode:
					            (tSubMenuItem == RECTIME_ITEM)?(uint8_t *)&tUI_CuSetting.RecInfo.tREC_Time:NULL;
			if(pUI_Mode)
			{
				uint8_t ubItemIdx = tRecSubSubMenuItem.tRecordS[tSubMenuItem].tSubMenuInfo.ubItemIdx;

				if(*pUI_Mode != ubItemIdx)
				{
					if((tSubMenuItem == RECMODE_ITEM) && (REC_TRIGGER != ubItemIdx))
					{
					#if APP_SD_FUNC_ENABLE
						#if !APP_REC_FUNC_ENABLE
						if((UI_VDORECLOOP_MODE == ubItemIdx) || (UI_VDORECMANU_MODE == ubItemIdx))
							break;
						#endif
                        if(UI_REC_START == tUI_RecPlayAct.tRecAct)
							UI_VideoRecordingExec(UI_REC_STOP);
						*pUI_Mode = ubItemIdx;
						tUI_CuSetting.tVdoMode = (REC_OFF == *pUI_Mode)?UI_PHOTOCAP_MODE:UI_RECORDING_MODE;
						UI_UpdateDevStatusInfo();
						if((UI_RECORDING_MODE == tUI_CuSetting.tVdoMode) && (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode))
						{
							UI_VideoRecordingExec(UI_REC_START);
							if((tUI_CuSetting.ubVdoRecStsCnt) || (UI_SDCARDFMT_STATE == tUI_State))
								break;
						}
                        else
                            KNL_SetRecordFunc(KNL_RECORDFUNC_DISABLE);
					#else
						break;
					#endif
					}
					else if(tSubMenuItem == RECTIME_ITEM)
					{
					#if (APP_SD_FUNC_ENABLE && APP_REC_FUNC_ENABLE)
						UI_RecordingAct_t tCurRecAct;

						tCurRecAct = tUI_RecPlayAct.tRecAct;
						if(UI_REC_START == tUI_RecPlayAct.tRecAct)
							UI_VideoRecordingExec(UI_REC_STOP);
						*pUI_Mode = ubItemIdx;
						if(tUI_CuSetting.RecInfo.tREC_Time == RECTIME_1MIN)
							REC_TimeSet(0,60);
						else if(tUI_CuSetting.RecInfo.tREC_Time == RECTIME_3MIN)
							REC_TimeSet(0,180);
						else if(tUI_CuSetting.RecInfo.tREC_Time == RECTIME_5MIN)
							REC_TimeSet(0,300);
						UI_UpdateDevStatusInfo();
						if(UI_REC_START == tCurRecAct)
							UI_VideoRecordingExec(UI_REC_START);
					#else
						break;
					#endif
					}
				}
			}
		}
		case EXIT_MENUFUNC:
		{
			OSD_IMG_INFO tOsdImgInfo[2];

			tOsdImgInfo[0].uwXStart = 625;
			tOsdImgInfo[0].uwYStart = 158;
			tOsdImgInfo[0].uwHSize  = 230;
			tOsdImgInfo[0].uwVSize  = 310;
			OSD_EraserImg2(&tOsdImgInfo[0]);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_REC1LOOPWR_ICON+tUI_CuSetting.RecInfo.tREC_Mode), 1, &tOsdImgInfo[0]);
			tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_REC1RT1MINWR_ICON+tUI_CuSetting.RecInfo.tREC_Time), 1, &tOsdImgInfo[0]);
			tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_REC1OPTMARKNOR_ICON, 2, &tOsdImgInfo[0]);
			tOsdImgInfo[0].uwYStart += (((tSubMenuItem == RECMODE_ITEM)?1:0) * 70);
			tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
			tOsdImgInfo[1].uwYStart += (((tSubMenuItem == RECMODE_ITEM)?0:1) * 70);
			tOSD_Img2(&tOsdImgInfo[1], OSD_UPDATE);
			ubUI_RecStsUpdateFlag = FALSE;
			tUI_State = UI_SUBMENU_STATE;
			break;
		}
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PhotoSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	if(tUI_State == UI_MAINMENU_STATE)
	{
		ubUI_RecSubMenuFlag = TRUE;
		UI_DrawDCIMFolderMenu();
		return;
	}
	UI_DCIMFolderSelection(tArrowKey);
}
//------------------------------------------------------------------------------
void UI_PhotoUpdateSubSubMenuItemIndex(UI_PhotoSubSubMenuItem_t *ptSubSubMenuItem, UI_PhotoSubMenuItemList_t *tSubMenuItem, uint8_t *Update_Flag)
{
	UI_CamNum_t tCamNum = tCamSelect.tCamNum4PhotoSub;
	switch(*tSubMenuItem)
	{
		case PHOTOFUNC_ITEM:
			ptSubSubMenuItem->tPhotoS[tCamNum][*tSubMenuItem].tSubMenuInfo.ubItemIdx = tUI_CamStatus[tCamNum].tPHOTO_Func;
			break;
		case PHOTORES_ITEM:
			ptSubSubMenuItem->tPhotoS[tCamNum][*tSubMenuItem].tSubMenuInfo.ubItemIdx = tUI_CamStatus[tCamNum].tPHOTO_Resolution;
			break;
		default:
			return;
	}
	*Update_Flag = TRUE;
}
//------------------------------------------------------------------------------
void UI_PhotoDrawSubSubMenuItem(UI_PhotoSubSubMenuItem_t *ptSubSubMenuItem, UI_PhotoSubMenuItemList_t *tSubMenuItem)
{
	switch(*tSubMenuItem)
	{
		case PHOTOFUNC_ITEM:
			break;
		case PHOTORES_ITEM:
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_PhotoSubSubMenuPage(UI_ArrowKey_t tArrowKey)
{
}
//------------------------------------------------------------------------------
void UI_PlaybackSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	if(UI_MAINMENU_STATE == tUI_State)
	{
		UI_DrawSubMenuPage(PLAYBACK_ITEM);
		return;
	}
	UI_DCIMFolderSelection(tArrowKey);
}
//------------------------------------------------------------------------------
void UI_PowerSaveSubMenuPage(UI_ArrowKey_t tArrowKey)
{
}
//------------------------------------------------------------------------------
void UI_DrawSysDateTime(UI_CalendarItem_t tShowItem, UI_IconType_t tIconType, UI_Calendar_t *ptSysCalendar)
{
	static OSD_IMG_INFO tNumOsdImgArrayInfo[22] = {0};
	static uint8_t ubUI_RdNumOsdImgFlag = FALSE;
	uint16_t uwImgXpos = 650, uwImgYpos = 188, uwImgH = 20, uwImgV = 40;
	uint8_t ubDateOffset[2] = {0}, ubItemOffset = 0, i;

	if(FALSE == ubUI_RdNumOsdImgFlag)
	{
		uint16_t uwSubSubMenuItemOsdImg[22] = {OSD2IMG_NUMBER0NOR_ICON, OSD2IMG_NUMBER0HL_ICON,
											   OSD2IMG_NUMBER1NOR_ICON, OSD2IMG_NUMBER1HL_ICON,
											   OSD2IMG_NUMBER2NOR_ICON, OSD2IMG_NUMBER2HL_ICON,
											   OSD2IMG_NUMBER3NOR_ICON, OSD2IMG_NUMBER3HL_ICON,
											   OSD2IMG_NUMBER4NOR_ICON, OSD2IMG_NUMBER4HL_ICON,
											   OSD2IMG_NUMBER5NOR_ICON, OSD2IMG_NUMBER5HL_ICON,
											   OSD2IMG_NUMBER6NOR_ICON, OSD2IMG_NUMBER6HL_ICON,
											   OSD2IMG_NUMBER7NOR_ICON, OSD2IMG_NUMBER7HL_ICON,
											   OSD2IMG_NUMBER8NOR_ICON, OSD2IMG_NUMBER8HL_ICON,
											   OSD2IMG_NUMBER9NOR_ICON, OSD2IMG_NUMBER9HL_ICON,
											   OSD2IMG_DTCOLONNOR_ICON, OSD2IMG_DTDASHNOR_ICON};
		tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuItemOsdImg[0], 22, &tNumOsdImgArrayInfo[0]);
		uwImgH = tNumOsdImgArrayInfo[0].uwHSize;
		uwImgV = tNumOsdImgArrayInfo[0].uwVSize;
		ubUI_RdNumOsdImgFlag = TRUE;
	}
	switch(tShowItem)
	{
		case ALLCALE_ITEM:
		case YEAR_ITEM:
			tNumOsdImgArrayInfo[4+tIconType].uwXStart = uwImgXpos;
			tNumOsdImgArrayInfo[4+tIconType].uwYStart = uwImgYpos;
			tOSD_Img2(&tNumOsdImgArrayInfo[4+tIconType], OSD_QUEUE);
			tNumOsdImgArrayInfo[tIconType].uwXStart   = uwImgXpos + uwImgH;
			tNumOsdImgArrayInfo[tIconType].uwYStart   = uwImgYpos;
			tOSD_Img2(&tNumOsdImgArrayInfo[tIconType], OSD_QUEUE);
			ubDateOffset[0] = (ptSysCalendar->uwYear - 2000) / 10;
			ubDateOffset[1] = (ptSysCalendar->uwYear - 2000) - (ubDateOffset[0] * 10);
			ubItemOffset = 2;
			for(i = 0; i < 2; i++)
			{
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwXStart = uwImgXpos + (ubItemOffset * uwImgH) + (i * uwImgH);
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwYStart = uwImgYpos;
				tOSD_Img2(&tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType], (i)?(tShowItem != ALLCALE_ITEM)?OSD_UPDATE:OSD_QUEUE:OSD_QUEUE);
			}
			if(tShowItem != ALLCALE_ITEM)
				break;
		case MONTH_ITEM:
			ubItemOffset = 5;
			ubDateOffset[0] = ptSysCalendar->ubMonth / 10;
			ubDateOffset[1] = ptSysCalendar->ubMonth - (ubDateOffset[0] * 10);
			for(i = 0; i < 2; i++)
			{
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwXStart = uwImgXpos + (ubItemOffset * uwImgH) + (i * uwImgH);
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwYStart = uwImgYpos;
				tOSD_Img2(&tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType], (i)?(tShowItem != ALLCALE_ITEM)?OSD_UPDATE:OSD_QUEUE:OSD_QUEUE);
			}
			if(tShowItem != ALLCALE_ITEM)
				break;
		case DATE_ITEM:
			ubItemOffset = 8;
			ubDateOffset[0] = ptSysCalendar->ubDate / 10;
			ubDateOffset[1] = ptSysCalendar->ubDate - (ubDateOffset[0] * 10);
			for(i = 0; i < 2; i++)
			{
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwXStart = uwImgXpos + (ubItemOffset * uwImgH) + (i * uwImgH);
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwYStart = uwImgYpos;
				tOSD_Img2(&tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType], (i)?(tShowItem != ALLCALE_ITEM)?OSD_UPDATE:OSD_QUEUE:OSD_QUEUE);
			}
			if(tShowItem != ALLCALE_ITEM)
				break;
		case HOUR_ITEM:
			ubDateOffset[0] = ptSysCalendar->ubHour / 10;
			ubDateOffset[1] = ptSysCalendar->ubHour - (ubDateOffset[0] * 10);
			for(i = 0; i < 2; i++)
			{
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwXStart = uwImgXpos + (i * uwImgH);
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwYStart = uwImgYpos + uwImgV;
				tOSD_Img2(&tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType], (i)?(tShowItem != ALLCALE_ITEM)?OSD_UPDATE:OSD_QUEUE:OSD_QUEUE);
			}
			if(tShowItem != ALLCALE_ITEM)
				break;
		case MIN_ITEM:
			ubItemOffset = 3;
			ubDateOffset[0] = ptSysCalendar->ubMin / 10;
			ubDateOffset[1] = ptSysCalendar->ubMin - (ubDateOffset[0] * 10);
			for(i = 0; i < 2; i++)
			{
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwXStart = uwImgXpos + (ubItemOffset * uwImgH) + (i * uwImgH);
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwYStart = uwImgYpos + uwImgV;
				tOSD_Img2(&tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType], (i)?(tShowItem != ALLCALE_ITEM)?OSD_UPDATE:OSD_QUEUE:OSD_QUEUE);
			}
			if(tShowItem != ALLCALE_ITEM)
				break;
		case SEC_ITEM:
			ubItemOffset = 6;
			ubDateOffset[0] = ptSysCalendar->ubSec / 10;
			ubDateOffset[1] = ptSysCalendar->ubSec - (ubDateOffset[0] * 10);
			for(i = 0; i < 2; i++)
			{
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwXStart = uwImgXpos + (ubItemOffset * uwImgH) + (i * uwImgH);
				tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType].uwYStart = uwImgYpos + uwImgV;
				tOSD_Img2(&tNumOsdImgArrayInfo[(ubDateOffset[i]*2)+tIconType], (i)?(tShowItem != ALLCALE_ITEM)?OSD_UPDATE:OSD_QUEUE:OSD_QUEUE);
			}
			break;
		default:
			return;
	}
	if(ALLCALE_ITEM == tShowItem)
	{
		ubItemOffset = 4;
		tNumOsdImgArrayInfo[21].uwXStart = uwImgXpos + (ubItemOffset * uwImgH);
		tNumOsdImgArrayInfo[21].uwYStart = uwImgYpos;
		tOSD_Img2(&tNumOsdImgArrayInfo[21], OSD_QUEUE);

		ubItemOffset = 7;
		tNumOsdImgArrayInfo[21].uwXStart = uwImgXpos + (ubItemOffset * uwImgH);
		tNumOsdImgArrayInfo[21].uwYStart = uwImgYpos;
		tOSD_Img2(&tNumOsdImgArrayInfo[21], OSD_QUEUE);

		ubItemOffset = 2;
		tNumOsdImgArrayInfo[20].uwXStart = uwImgXpos + (ubItemOffset * uwImgH);
		tNumOsdImgArrayInfo[20].uwYStart = uwImgYpos + uwImgV;
		tOSD_Img2(&tNumOsdImgArrayInfo[20], OSD_QUEUE);

		ubItemOffset = 5;
		tNumOsdImgArrayInfo[20].uwXStart = uwImgXpos + (ubItemOffset * uwImgH);
		tNumOsdImgArrayInfo[20].uwYStart = uwImgYpos + uwImgV;
		tOSD_Img2(&tNumOsdImgArrayInfo[20], OSD_UPDATE);
	}
}
//------------------------------------------------------------------------------
#define UI_SETTINGSUB_OPTOFFSET	60
int UI_DrawSettingSubSubMenuPage(UI_SettingSubMenuItemList_t *tSubMenuItem)
{
	OSD_IMG_INFO tOsdImgInfo;
	int iRet = -1;

	switch(*tSubMenuItem)
	{
		case CAMERAMODE_ITEM:
		{
			uint16_t uwSubSubMenuItemOsdImg[CAMS_BWMODE_MAX] = {OSD2IMG_CAMS1T30MODENOR_ICON, OSD2IMG_CAMS1T60MODENOR_ICON,
																OSD2IMG_CAMS2TMODENOR_ICON, OSD2IMG_CAMS4TMODENOR_ICON};
			uint8_t ubImgIdx;

			uwSubSubMenuItemOsdImg[tUI_CuSetting.tCamsBwMode] += UI_ICON_HIGHLIGHT;
			for(ubImgIdx = 0; ubImgIdx < CAMS_BWMODE_MAX; ubImgIdx++)
			{
				tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuItemOsdImg[ubImgIdx], 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			}
			iRet = CAMERAMODE_ITEM;
			break;
		}
		case DATETIME_ITEM:
		{
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DT_SUBMENUICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
		#if (BSP_RTC_TIMER_SEL == RTC_TIMER_EXTERNAL)
			RTC_PCF85063A_Calendar_t tCalendar;

			RTC_PCF85063A_GetCalendar((RTC_PCF85063A_Calendar_t *)(&tCalendar));
			tUI_CuSetting.tSysCalendar.uwYear 	= tCalendar.uwYear;
			tUI_CuSetting.tSysCalendar.ubMonth 	= tCalendar.ubMonth;
			tUI_CuSetting.tSysCalendar.ubDate	= tCalendar.ubDate;
			tUI_CuSetting.tSysCalendar.ubHour	= tCalendar.ubHour;
			tUI_CuSetting.tSysCalendar.ubMin	= tCalendar.ubMin;
			tUI_CuSetting.tSysCalendar.ubSec	= tCalendar.ubSec;
		#endif
			UI_DrawSysDateTime(ALLCALE_ITEM, UI_ICON_NORMAL, &tUI_CuSetting.tSysCalendar);
			iRet = -1;
			break;
		}
		case AUTOSCAN_ITEM:
		{
			OSD_IMG_INFO tAutoScanOsdImgInfo[13];
			UI_CamNum_t tScanCamNum, tCamNum;
			uint8_t ubImgIdx;

			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DTOPTNOR_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwYStart += (SCANDUTY_ITEM * UI_SETTINGSUB_OPTOFFSET);
			OSD_EraserImg2(&tOsdImgInfo);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRRDYMASK_ICON, 13, &tAutoScanOsdImgInfo[0]);
			for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
			{
				ubImgIdx = (tCamNum * 3) + ((CAM1 == tCamNum)?UI_ICON_HIGHLIGHT:UI_ICON_NORMAL);
				tScanCamNum = tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamNum];
				if((CAMS_2T_BWMODE == tUI_CuSetting.tCamsBwMode) && (tCamNum > CAM2))
					tScanCamNum = NO_CAM;
				if(((CAMS_1T30_BWMODE == tUI_CuSetting.tCamsBwMode) ||
				    (CAMS_1T60_BWMODE == tUI_CuSetting.tCamsBwMode)) && (tCamNum > CAM1))
					tScanCamNum = NO_CAM;
				if(NO_CAM != tScanCamNum)
				{
					ubImgIdx += ((CAM1 == tCamNum)?UI_ICON_NORMAL:UI_ICON_READY);
					tAutoScanOsdImgInfo[0].uwXStart = 756;
					tAutoScanOsdImgInfo[0].uwYStart = 228 + (tCamNum * UI_SETTINGSUB_OPTOFFSET);
					tOSD_Img2(&tAutoScanOsdImgInfo[0], OSD_QUEUE);
				}
				tAutoScanOsdImgInfo[ubImgIdx + 1].uwXStart = 593;
				tAutoScanOsdImgInfo[ubImgIdx + 1].uwYStart = 228 + (tCamNum * UI_SETTINGSUB_OPTOFFSET);
				tOSD_Img2(&tAutoScanOsdImgInfo[ubImgIdx + 1], (tUI_CuSetting.ubTotalCamNum == (tCamNum + 1))?OSD_UPDATE:OSD_QUEUE);
			}
			iRet = AUTOSCAN_ITEM;
			break;
		}
		case SCANDUTY_ITEM:
		{
			UI_DrawScanDuty(UI_ICON_HIGHLIGHT, tUI_CuSetting.AutoScan.ubScanDuty);
			iRet = SCANDUTY_ITEM;
			break;
		}
		default:
			break;
	}
	return iRet;
}
//------------------------------------------------------------------------------
void UI_SettingSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	UI_MenuAct_t tMenuAct;

	if(tUI_State == UI_MAINMENU_STATE)
	{
		UI_DrawSubMenuPage(SETTING_ITEM);
		return;
	}
	tMenuAct = UI_KeyEventMap2SubMenuInfo(&tArrowKey, &tUI_SubMenuItem[SETTING_ITEM]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
		{
			uint16_t uwSubMenuItemOsdImg[SETTINGITEM_MAX] = {OSD2IMG_CAMSMODENOR_ITEM, OSD2IMG_DTNOR_ITEM, OSD2IMG_AUTOSCANNOR_ITEM, OSD2IMG_SCANDUTYNOR_ITEM, OSD2IMG_LLMNOR_ITEM};
			uint8_t ubSubMenuItemPreIdx = tUI_SubMenuItem[SETTING_ITEM].tSubMenuInfo.ubItemPreIdx;
			uint8_t ubSubMenuItemIdx = tUI_SubMenuItem[SETTING_ITEM].tSubMenuInfo.ubItemIdx;
			if((LOWLATYMODE_ITEM == ubSubMenuItemIdx) || (LOWLATYMODE_ITEM == ubSubMenuItemPreIdx))
			{
				OSD_IMG_INFO tOsdImgInfo;
				tOSD_GetOsdImgInfor(1, OSD_IMG2, (((LOWLATYMODE_ITEM == ubSubMenuItemIdx)?OSD2IMG_LLMOFFHL_ICON:OSD2IMG_LLMOFFNOR_ICON) + tUI_CuSetting.tLLMode), 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			}			
			UI_DrawHLandNormalIcon(uwSubMenuItemOsdImg[ubSubMenuItemPreIdx], (uwSubMenuItemOsdImg[ubSubMenuItemIdx] + UI_ICON_HIGHLIGHT));
			break;
		}
		case DRAW_MENUPAGE:
		{
			UI_SettingSubMenuItemList_t tSubMenuItemIdx = (UI_SettingSubMenuItemList_t)tUI_SubMenuItem[SETTING_ITEM].tSubMenuInfo.ubItemIdx;
			OSD_IMG_INFO tOsdImgInfo;
			int iOptMarkOffset = -1;

			if(LOWLATYMODE_ITEM == tSubMenuItemIdx)
			{
			#ifdef S2019A
				tUI_CuSetting.tLLMode = (LLATYM_OFF == tUI_CuSetting.tLLMode)?LLATYM_ON:LLATYM_OFF;
				tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_LLMOFFHL_ICON + tUI_CuSetting.tLLMode), 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
				sPRF_EnLowLatencyMode(tUI_CuSetting.tLLMode);
			#endif
				break;
			}
			iOptMarkOffset = UI_DrawSettingSubSubMenuPage(&tSubMenuItemIdx);
			if(iOptMarkOffset != -1)
			{
				uint16_t uwYStart;

				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DTOPTHL_ICON, 1, &tOsdImgInfo);
				uwYStart = tOsdImgInfo.uwYStart;
				tOsdImgInfo.uwYStart += (SCANDUTY_ITEM * UI_SETTINGSUB_OPTOFFSET);
				OSD_EraserImg2(&tOsdImgInfo);
				tOsdImgInfo.uwYStart = uwYStart;
				tOsdImgInfo.uwYStart += (iOptMarkOffset * UI_SETTINGSUB_OPTOFFSET);
				tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			}
			tUI_State = UI_SUBSUBMENU_STATE;
			break;
		}
		case EXIT_MENUFUNC:
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_SettingUpdateSubSubMenuItemIndex(UI_SettingSubSubMenuItem_t *ptSubSubMenuItem, UI_SettingSubMenuItemList_t *tSubMenuItem, uint8_t *Update_Flag)
{
	switch(*tSubMenuItem)
	{
		case CAMERAMODE_ITEM:
			ptSubSubMenuItem->tSettingS[*tSubMenuItem].tSubMenuInfo.ubItemIdx = tUI_CuSetting.tCamsBwMode;
			break;
		case SCANDUTY_ITEM:
			ptSubSubMenuItem->tSettingS[*tSubMenuItem].tSubMenuInfo.ubItemIdx = tUI_CuSetting.AutoScan.ubScanDuty;
			break;
		default:
			return;
	}
	*Update_Flag = TRUE;
}
//------------------------------------------------------------------------------
void UI_SettingDrawSubSubMenuItem(UI_SettingSubSubMenuItem_t *ptSubSubMenuItem, UI_SettingSubMenuItemList_t *tSubMenuItem)
{
	uint8_t ubSubSubMenuItemPreIdx = ptSubSubMenuItem->tSettingS[*tSubMenuItem].tSubMenuInfo.ubItemPreIdx;
	uint8_t ubSubSubMenuItemIdx = ptSubSubMenuItem->tSettingS[*tSubMenuItem].tSubMenuInfo.ubItemIdx;
	switch(*tSubMenuItem)
	{
		case CAMERAMODE_ITEM:
		{
			uint16_t uwSubSubMenuItemOsdImg[CAMS_BWMODE_MAX] = {OSD2IMG_CAMS1T30MODENOR_ICON, OSD2IMG_CAMS1T60MODENOR_ICON, OSD2IMG_CAMS2TMODENOR_ICON, OSD2IMG_CAMS4TMODENOR_ICON};

			UI_DrawHLandNormalIcon(uwSubSubMenuItemOsdImg[ubSubSubMenuItemPreIdx], (uwSubSubMenuItemOsdImg[ubSubSubMenuItemIdx]+UI_ICON_HIGHLIGHT));
			break;
		}
		case AUTOSCAN_ITEM:
		{
			OSD_IMG_INFO tOsdImgInfo;
			uint16_t uwSubSubMenuPreItemOsdImgIdx, uwSubSubMenuItemOsdImgIdx;

			uwSubSubMenuPreItemOsdImgIdx = OSD2IMG_PAIRCAM1NOR_ICON + (ubSubSubMenuItemPreIdx * 3) + ((NO_CAM != tUI_CuSetting.AutoScan.tAutoScanCamPool[ubSubSubMenuItemPreIdx])?UI_ICON_READY:UI_ICON_NORMAL);
			uwSubSubMenuItemOsdImgIdx    = OSD2IMG_PAIRCAM1NOR_ICON + (ubSubSubMenuItemIdx * 3) + UI_ICON_HIGHLIGHT;
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuPreItemOsdImgIdx, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart = 593;
			tOsdImgInfo.uwYStart = 228 + (ubSubSubMenuItemPreIdx * UI_SETTINGSUB_OPTOFFSET);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSubSubMenuItemOsdImgIdx, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart = 593;
			tOsdImgInfo.uwYStart = 228 + (ubSubSubMenuItemIdx * UI_SETTINGSUB_OPTOFFSET);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			break;
		}
		case SWUSBDMODE_ITEM:
		{
			uint16_t uwSubSubMenuItemOsdImg[2] = {OSD2IMG_FWUDISABLENOR_ICON, OSD2IMG_FWUENNOR_ICON};

			UI_DrawHLandNormalIcon(uwSubSubMenuItemOsdImg[ubSubSubMenuItemPreIdx], (uwSubSubMenuItemOsdImg[ubSubSubMenuItemIdx]+UI_ICON_HIGHLIGHT));
			break;
		}
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_SettingSubSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	static UI_SettingSubSubMenuItem_t tSettingSubSubMenuItem = 
	{
		{
		   { 0, CAMS_BWMODE_MAX	},
		   { 0, 0 				},
		   { 0, 4 				},
		   { 100, 0				},
		   { 0, 2 				},
		   { 0, 0 				},
		},
	};
	static uint8_t ubUI_SettingStsUpdateFlag = FALSE, ubUI_ScanParamUpeFlag = FALSE;
	UI_SettingSubMenuItemList_t tSubMenuItem = (UI_SettingSubMenuItemList_t)tUI_SubMenuItem[SETTING_ITEM].tSubMenuInfo.ubItemIdx;
	UI_MenuAct_t tMenuAct;
	OSD_IMG_INFO tOsdImgInfo;
	UI_CamsBwMode_t tBwMode = tUI_CuSetting.tCamsBwMode;

	tSettingSubSubMenuItem.tSettingS[2].ubItemCount = tUI_CuSetting.ubTotalCamNum;
	if(DISPLAY_4T1R == DISPLAY_MODE)
	{
		switch(tUI_CuSetting.tCamsBwMode)
		{
			case CAMS_1T30_BWMODE:
			case CAMS_1T60_BWMODE:
				tSettingSubSubMenuItem.tSettingS[2].ubItemCount = 1;
				break;
			case CAMS_2T_BWMODE:
				tSettingSubSubMenuItem.tSettingS[2].ubItemCount = 2;
				break;
			default:
				break;
		}
	}
	if(FALSE == ubUI_SettingStsUpdateFlag)
		UI_SettingUpdateSubSubMenuItemIndex(&tSettingSubSubMenuItem, &tSubMenuItem, &ubUI_SettingStsUpdateFlag);
	tMenuAct = UI_KeyEventMap2SubSubMenuInfo(&tArrowKey, &tSettingSubSubMenuItem.tSettingS[tSubMenuItem]);
	switch(tMenuAct)
	{
		case DRAW_HIGHLIGHT_MENUICON:
			UI_SettingDrawSubSubMenuItem(&tSettingSubSubMenuItem, &tSubMenuItem);
			break;
		case EXECUTE_MENUFUNC:
			if(CAMERAMODE_ITEM == tSubMenuItem)
			{
				APP_EventMsg_t tUI_TrxBwSwMsg = {0};

				tBwMode = (UI_CamsBwMode_t)tSettingSubSubMenuItem.tSettingS[CAMERAMODE_ITEM].tSubMenuInfo.ubItemIdx;
				if((CAMS_4T_BWMODE == tBwMode) && (tUI_CuSetting.ubTotalCamNum < DISPLAY_4T1R))
					break;
				if((CAMS_2T_BWMODE == tBwMode) && (tUI_CuSetting.ubTotalCamNum < DISPLAY_2T1R))
					break;
				if(tBwMode != tUI_CuSetting.tCamsBwMode)
				{
					if(UI_REC_START == tUI_RecPlayAct.tRecAct)
						UI_VideoRecordingExec(UI_REC_STOP);
					tUI_TrxBwSwMsg.ubAPP_Event 	 	= APP_TRXBWSW_EVENT;
					tUI_TrxBwSwMsg.ubAPP_Message[0] = 1;
					tUI_TrxBwSwMsg.ubAPP_Message[1] = tBwMode;
					UI_SendMessageToAPP(&tUI_TrxBwSwMsg);
				}
			}
			if(AUTOSCAN_ITEM == tSubMenuItem)
			{
				UI_CamNum_t tCamNum;

				tCamNum = (UI_CamNum_t)tSettingSubSubMenuItem.tSettingS[AUTOSCAN_ITEM].tSubMenuInfo.ubItemIdx;
				tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamNum] = (NO_CAM == tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamNum])?tCamNum:NO_CAM;
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PAIRRDYMASK_ICON, 1, &tOsdImgInfo);
				tOsdImgInfo.uwXStart = 756;
				tOsdImgInfo.uwYStart = 228 + (tCamNum * UI_SETTINGSUB_OPTOFFSET);
				if(NO_CAM == tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamNum])
					OSD_EraserImg2(&tOsdImgInfo);
				else
					tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
				ubUI_ScanParamUpeFlag = TRUE;
				break;
			}
			if(SCANDUTY_ITEM == tSubMenuItem)
			{
				tUI_CuSetting.AutoScan.ubScanDuty = tSettingSubSubMenuItem.tSettingS[SCANDUTY_ITEM].tSubMenuInfo.ubItemIdx;
				ubUI_ScanParamUpeFlag = TRUE;
			}
			if(SWUSBDMODE_ITEM == tSubMenuItem)
			{
				if(tSettingSubSubMenuItem.tSettingS[SWUSBDMODE_ITEM].tSubMenuInfo.ubItemIdx)
					FWU_Enable();
				else
					FWU_Disable();
				tSettingSubSubMenuItem.tSettingS[SWUSBDMODE_ITEM].tSubMenuInfo.ubItemIdx = 0;
			}
		case EXIT_MENUFUNC:
			tOsdImgInfo.uwXStart = 533;
			tOsdImgInfo.uwYStart = 106;
			tOsdImgInfo.uwHSize  = 400;
			tOsdImgInfo.uwVSize  = 500;
			OSD_EraserImg2(&tOsdImgInfo);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_CAMS1T30MODE_ITEM + tBwMode), 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_DTOPTNOR_ICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOsdImgInfo.uwYStart += (SCANDUTY_ITEM * UI_SETTINGSUB_OPTOFFSET);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			UI_DrawScanDuty(UI_ICON_NORMAL, tUI_CuSetting.AutoScan.ubScanDuty);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SCADUTYUNIT_ICON, 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_LLMOFFNOR_ICON + tUI_CuSetting.tLLMode), 1, &tOsdImgInfo);
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			if((TRUE == ubUI_ScanParamUpeFlag) && ((AUTOSCAN_ITEM == tSubMenuItem) || (SCANDUTY_ITEM == tSubMenuItem)))
			{
				UI_UpdateDevStatusInfo();
				ubUI_ScanParamUpeFlag = FALSE;
			}
			tSettingSubSubMenuItem.tSettingS[AUTOSCAN_ITEM].tSubMenuInfo.ubItemIdx = 0;
			tUI_State = UI_SUBMENU_STATE;
			ubUI_SettingStsUpdateFlag = FALSE;
			break;
		default:
			if((DATETIME_ITEM == tSubMenuItem) && (RIGHT_ARROW == tArrowKey))
			{
				UI_DrawSysDateTime(YEAR_ITEM, UI_ICON_HIGHLIGHT, &tUI_CuSetting.tSysCalendar);
				tUI_State = UI_SUBSUBSUBMENU_STATE;
			}
			if((SCANDUTY_ITEM == tSubMenuItem) && ((UP_ARROW == tArrowKey) || (DOWN_ARROW == tArrowKey)))
			{
				uint8_t ubScanDuty = 0;

				ubScanDuty = tSettingSubSubMenuItem.tSettingS[SCANDUTY_ITEM].tSubMenuInfo.ubItemIdx;
				ubScanDuty = (UP_ARROW == tArrowKey)?((ubScanDuty + 1 > UI_SCAN_DUTY_MAX)?UI_SCAN_DUTY_MAX:++ubScanDuty):((ubScanDuty - 1 < UI_SCAN_DUTY_MIN)?UI_SCAN_DUTY_MIN:--ubScanDuty);
				tSettingSubSubMenuItem.tSettingS[SCANDUTY_ITEM].tSubMenuInfo.ubItemIdx = ubScanDuty;
				UI_DrawScanDuty(UI_ICON_HIGHLIGHT, ubScanDuty);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SCADUTYUNIT_ICON, 1, &tOsdImgInfo);
				tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
				break;
			}
			break;
	}
}
//------------------------------------------------------------------------------
void UI_SettingSysDateTimeSubSubMenuPage(UI_ArrowKey_t tArrowKey)
{
	static UI_SettingSubSubSubItem_t tSysDtSubSubSubItem = {YEAR_ITEM, YEAR_ITEM};
	static UI_Calendar_t tUI_SetSysCalendar;
	static uint8_t ubUI_SetSysDtFlag = FALSE;
	uint16_t *pDT_YearNum;
	uint8_t *pDT_Num[ALLCALE_ITEM];
	uint16_t uwDT_MaxYearNum = 2098, uwDT_MinYearNum = 2015;
	uint8_t ubDT_MaxNum[ALLCALE_ITEM] = {0, 12, 31, 23, 59, 59};
	uint8_t ubDT_MinNum[ALLCALE_ITEM] = {0,  1,  1,  0,  0,  0};
	uint8_t ubDT_UpdateItem = tSysDtSubSubSubItem.ubItemIdx;

	if(FALSE == ubUI_SetSysDtFlag)
	{
		memcpy((UI_Calendar_t *)&tUI_SetSysCalendar, (UI_Calendar_t *)&tUI_CuSetting.tSysCalendar, sizeof(UI_Calendar_t));
		ubUI_SetSysDtFlag	= TRUE;
	}
	pDT_YearNum 		= (uint16_t *)&tUI_SetSysCalendar.uwYear;
	pDT_Num[MONTH_ITEM] = (uint8_t *)&tUI_SetSysCalendar.ubMonth;
	pDT_Num[DATE_ITEM] 	= (uint8_t *)&tUI_SetSysCalendar.ubDate;
	pDT_Num[HOUR_ITEM] 	= (uint8_t *)&tUI_SetSysCalendar.ubHour;
	pDT_Num[MIN_ITEM] 	= (uint8_t *)&tUI_SetSysCalendar.ubMin;
	pDT_Num[SEC_ITEM] 	= (uint8_t *)&tUI_SetSysCalendar.ubSec;
	switch(tArrowKey)
	{
		case UP_ARROW:
			if(ubDT_UpdateItem == YEAR_ITEM)
			{
				if((NULL == pDT_YearNum) || (*pDT_YearNum >= uwDT_MaxYearNum))
					return;
				(*pDT_YearNum)++;
			}
			else
			{
				if((NULL == pDT_Num[ubDT_UpdateItem]) || (*pDT_Num[ubDT_UpdateItem] >= ubDT_MaxNum[ubDT_UpdateItem]))
					return;
				(*pDT_Num[ubDT_UpdateItem])++;
			}
			UI_DrawSysDateTime((UI_CalendarItem_t)ubDT_UpdateItem, UI_ICON_HIGHLIGHT, &tUI_SetSysCalendar);
			return;
		case DOWN_ARROW:
			if(ubDT_UpdateItem == YEAR_ITEM)
			{
				if((NULL == pDT_YearNum) || (*pDT_YearNum == uwDT_MinYearNum))
					return;
				(*pDT_YearNum)--;
			}
			else
			{
				if((NULL == pDT_Num[ubDT_UpdateItem]) || (*pDT_Num[ubDT_UpdateItem] == ubDT_MinNum[ubDT_UpdateItem]))
					return;
				(*pDT_Num[ubDT_UpdateItem])--;
			}
			UI_DrawSysDateTime((UI_CalendarItem_t)ubDT_UpdateItem, UI_ICON_HIGHLIGHT, &tUI_SetSysCalendar);
			return;
		case ENTER_ARROW:
		case LEFT_ARROW:
			if((tSysDtSubSubSubItem.ubItemIdx == YEAR_ITEM) || (ENTER_ARROW == tArrowKey))
			{
				if(memcmp((UI_Calendar_t *)&tUI_SetSysCalendar, (UI_Calendar_t *)&tUI_CuSetting.tSysCalendar, sizeof(UI_Calendar_t)))
				{
					memcpy((UI_Calendar_t *)&tUI_CuSetting.tSysCalendar, (UI_Calendar_t *)&tUI_SetSysCalendar, sizeof(UI_Calendar_t));
				#if (BSP_RTC_TIMER_SEL == RTC_TIMER_INTERNAL)
					if(iRTC_SetBaseCalendar((RTC_Calendar_t *)(&tUI_CuSetting.tSysCalendar)) != RTC_OK)
						printd(DBG_ErrorLvl, "Calendar base setting fail !\n");
					else
						RTC_SetCalendar((RTC_Calendar_t *)(&tUI_CuSetting.tSysCalendar));
				#elif (BSP_RTC_TIMER_SEL == RTC_TIMER_EXTERNAL)
					RTC_PCF85063A_Calendar_t tCalendar;

					tCalendar.uwYear  = tUI_CuSetting.tSysCalendar.uwYear;
					tCalendar.ubMonth = tUI_CuSetting.tSysCalendar.ubMonth;
					tCalendar.ubDate  = tUI_CuSetting.tSysCalendar.ubDate;
					tCalendar.ubHour  = tUI_CuSetting.tSysCalendar.ubHour;
					tCalendar.ubMin   = tUI_CuSetting.tSysCalendar.ubMin;
					tCalendar.ubSec   = tUI_CuSetting.tSysCalendar.ubSec;
					RTC_PCF85063A_SetCalendar((RTC_PCF85063A_Calendar_t *)(&tCalendar));
				#endif
					UI_UpdateDevStatusInfo();
					UI_DrawSysDateTime((UI_CalendarItem_t)tSysDtSubSubSubItem.ubItemIdx, UI_ICON_NORMAL, &tUI_CuSetting.tSysCalendar);
				}
				#if APP_TIMESTAMP_FUNC_ENABLE
                KNL_SyncTimeStamp2TX();
				#endif
				tSysDtSubSubSubItem.ubItemPreIdx = YEAR_ITEM;
				tSysDtSubSubSubItem.ubItemIdx    = YEAR_ITEM;
				ubUI_SetSysDtFlag = FALSE;
				tUI_State = UI_SUBSUBMENU_STATE;
				return;
			}
			tSysDtSubSubSubItem.ubItemPreIdx = tSysDtSubSubSubItem.ubItemIdx;
			tSysDtSubSubSubItem.ubItemIdx--;
			break;
		case RIGHT_ARROW:
			if(tSysDtSubSubSubItem.ubItemIdx == SEC_ITEM)
				return;
			tSysDtSubSubSubItem.ubItemPreIdx = tSysDtSubSubSubItem.ubItemIdx;
			tSysDtSubSubSubItem.ubItemIdx++;
			break;
		default:
			return;
	}
	UI_DrawSysDateTime((UI_CalendarItem_t)tSysDtSubSubSubItem.ubItemIdx,    UI_ICON_HIGHLIGHT, &tUI_SetSysCalendar);
	UI_DrawSysDateTime((UI_CalendarItem_t)tSysDtSubSubSubItem.ubItemPreIdx, UI_ICON_NORMAL,    &tUI_SetSysCalendar);
}
//------------------------------------------------------------------------------
void UI_ResetSubMenuInfo(void)
{
	uint8_t i;

	for(i = 0; i < MENUITEM_MAX; i++)
		memset(&tUI_SubMenuItem[i].tSubMenuInfo, 0, sizeof(UI_MenuItem_t));
}
//------------------------------------------------------------------------------
void UI_ResetSubSubMenuInfo(void)
{
}
//------------------------------------------------------------------------------
UI_CamNum_t UI_ChangeSelectCamNum4UiMenu(UI_CamNum_t *tCurrentCamNum, UI_ArrowKey_t *ptArrowKey)
{
	UI_CamNum_t tChangeCamNum = NO_CAM;
	UI_CamNum_t tCamNum 	  = (UI_CamNum_t)*tCurrentCamNum;
	UI_CamNum_t tMaxCamNum 	  = (DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)?CAM_4T:
	                            (DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?CAM_2T:CAM_4T;

	if(tCamNum > ((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)?((VDO_DISP_TYPE == KNL_DISP_H)?H_TYPE_ITEM:QUAD_TYPE_ITEM):tMaxCamNum))
		return NO_CAM;
	switch(*ptArrowKey)
	{
		case LEFT_ARROW:
			if(tCamNum == CAM1)
				return NO_CAM;
			if(DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)
			{
				if((tUI_CuSetting.ubPairedCamNum > 1) && (tCamNum > DUAL_TYPE_ITEM))
					return (UI_CamNum_t)(tCamNum-1);
				else if((tUI_CuSetting.ubPairedCamNum == 1) && (tCamNum > DUAL_TYPE_ITEM))
					return (UI_CamNum_t)(tCamNum-2);
				if(tCamNum == DUAL_TYPE_ITEM)
					tCamNum = CAM_4T;
			}
			for(;tCamNum > CAM1; tCamNum--)
			{
			#ifdef RTC676x
				if(tUI_CamStatus[tCamNum-1].ulCAM_ID != INVALID_ID)
			#else
				if((tUI_CamStatus[tCamNum-1].ulCAM_ID != INVALID_ID) &&
				   (tUI_CamStatus[tCamNum-1].tCamConnSts == CAM_ONLINE))
			#endif
				{
					tChangeCamNum = (UI_CamNum_t)(tCamNum-1);
					break;
				}
			}
			break;
		case RIGHT_ARROW:
			if((tCamNum+1) >= tMaxCamNum)
			{
				if(DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)
					return ((tCamNum+1) > ((VDO_DISP_TYPE == KNL_DISP_H)?H_TYPE_ITEM:QUAD_TYPE_ITEM))?NO_CAM:(tUI_CuSetting.ubPairedCamNum > 1)?((UI_CamNum_t)(tCamNum+1)):(UI_CamNum_t)((VDO_DISP_TYPE == KNL_DISP_H)?H_TYPE_ITEM:QUAD_TYPE_ITEM);
				else
					return tMaxCamNum;
			}
			tChangeCamNum = tMaxCamNum;
			for(;tCamNum < (tMaxCamNum - 1); tCamNum++)
			{
			#ifdef RTC676x
				if(tUI_CamStatus[tCamNum+1].ulCAM_ID != INVALID_ID)
			#else
				if((tUI_CamStatus[tCamNum+1].ulCAM_ID != INVALID_ID) &&
				   (tUI_CamStatus[tCamNum+1].tCamConnSts == CAM_ONLINE))
			#endif
				{
					tChangeCamNum = (UI_CamNum_t)(tCamNum+1);
					break;
				}
			}
			if((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (tChangeCamNum == tMaxCamNum))
				tChangeCamNum = (tUI_CuSetting.ubPairedCamNum >= 1)?(UI_CamNum_t)DUAL_TYPE_ITEM:(UI_CamNum_t)((VDO_DISP_TYPE == KNL_DISP_H)?H_TYPE_ITEM:QUAD_TYPE_ITEM);
			break;
		default:
			break;
	}
	return tChangeCamNum;
}
//------------------------------------------------------------------------------
void UI_DrawHLandNormalIcon(uint16_t uwNormalOsdImgIdx, uint16_t uwHighLigthOsdImgIdx)
{
	OSD_IMG_INFO tOsdImgInfo;

	//! Draw normal item
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwNormalOsdImgIdx, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	//! Draw highlight item
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwHighLigthOsdImgIdx, 1, &tOsdImgInfo);
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
UI_MenuAct_t UI_KeyEventMap2SubMenuInfo(UI_ArrowKey_t *ptArrowKey, UI_SubMenuItem_t *ptSubMenu)
{
	uint8_t ubCurrentSubMenuItemIdx = ptSubMenu->tSubMenuInfo.ubItemIdx;
	uint8_t ubNextSubMenuItemIdx = 0;

	switch(*ptArrowKey)
	{
		case UP_ARROW:
			if(ubCurrentSubMenuItemIdx <= ptSubMenu->ubFirstItem)
				return NOT_ACTION;
			ubNextSubMenuItemIdx = ubCurrentSubMenuItemIdx - 1;
			break;
		case DOWN_ARROW:
			if((ubCurrentSubMenuItemIdx+1) >= ptSubMenu->ubItemCount)
				return NOT_ACTION;
			ubNextSubMenuItemIdx = ubCurrentSubMenuItemIdx + 1;
			break;
		case RIGHT_ARROW:
		case ENTER_ARROW:
			return DRAW_MENUPAGE;
		case EXIT_ARROW:
			return EXIT_MENUFUNC;
		default:
			return NOT_ACTION;
	}
	ptSubMenu->tSubMenuInfo.ubItemPreIdx = ubCurrentSubMenuItemIdx;
	ptSubMenu->tSubMenuInfo.ubItemIdx    = ubNextSubMenuItemIdx;
	return DRAW_HIGHLIGHT_MENUICON;
}
//------------------------------------------------------------------------------
UI_MenuAct_t UI_KeyEventMap2SubSubMenuInfo(UI_ArrowKey_t *ptArrowKey, UI_SubMenuItem_t *ptSubSubMenuItem)
{
	uint8_t ubCurrentSubSubMenuItemIdx = 0;
	uint8_t ubNextSubSubMenuItemIdx = 0;

	ubCurrentSubSubMenuItemIdx = ptSubSubMenuItem->tSubMenuInfo.ubItemIdx;
	switch(*ptArrowKey)
	{
		case UP_ARROW:
			if(ubCurrentSubSubMenuItemIdx <= ptSubSubMenuItem->ubFirstItem)
				return NOT_ACTION;
			ubNextSubSubMenuItemIdx = ubCurrentSubSubMenuItemIdx - 1;
			break;
		case DOWN_ARROW:
			if((ubCurrentSubSubMenuItemIdx+1) >= ptSubSubMenuItem->ubItemCount)
				return NOT_ACTION;
			ubNextSubSubMenuItemIdx = ubCurrentSubSubMenuItemIdx + 1;
			break;
		case ENTER_ARROW:
			return EXECUTE_MENUFUNC;
		case LEFT_ARROW:
			return EXIT_MENUFUNC;
		default:
			return NOT_ACTION;
	}
	ptSubSubMenuItem->tSubMenuInfo.ubItemPreIdx = ubCurrentSubSubMenuItemIdx;
	ptSubSubMenuItem->tSubMenuInfo.ubItemIdx    = ubNextSubSubMenuItemIdx;
	return DRAW_HIGHLIGHT_MENUICON;
}
//------------------------------------------------------------------------------
void UI_UpdateBriLvlIcon(void)
{
	if((UI_SHOWSTSICON_STATE != tUI_State) ||
	   (!tUI_CuSetting.BriLvL.ubBL_UpdateCnt))
		return;
	if(!(--tUI_CuSetting.BriLvL.ubBL_UpdateCnt))
	{
		OSD_IMG_INFO tOsdImgInfo;

		UI_ClearCamConnectStatusFlag();
		tOsdImgInfo.uwHSize  = 152;
		tOsdImgInfo.uwVSize  = 100;
		tOsdImgInfo.uwXStart = uwOSD_GetHSize() - tOsdImgInfo.uwHSize;
		tOsdImgInfo.uwYStart = 100;
		OSD_EraserImg2(&tOsdImgInfo);
		tUI_State = UI_DISPLAY_STATE;
	}
}
//------------------------------------------------------------------------------
void UI_UpdateVolLvlIcon(void)
{
	if((UI_SHOWSTSICON_STATE != tUI_State) ||
	   (!tUI_CuSetting.VolLvL.ubVOL_UpdateCnt))
		return;
	if(!(--tUI_CuSetting.VolLvL.ubVOL_UpdateCnt))
	{
		OSD_IMG_INFO tOsdImgInfo;

		UI_ClearCamConnectStatusFlag();
		tOsdImgInfo.uwHSize  = 152;
		tOsdImgInfo.uwVSize  = 100;
		tOsdImgInfo.uwXStart = uwOSD_GetHSize() - tOsdImgInfo.uwHSize;
		tOsdImgInfo.uwYStart = 100;
		OSD_EraserImg2(&tOsdImgInfo);
		tUI_State = UI_DISPLAY_STATE;
	}
}
//------------------------------------------------------------------------------
void UI_UpdateOsdImg4MultiView(UI_CamViewType_t tView_Type, OSD_RESULT(*pOsdImgFuncPtr)(OSD_IMG_INFO *, OSD_UPDATE_TYP), OSD_IMG_INFO *pOsdImgInfo)
{
	uint16_t uwLcd_HSize = uwOSD_GetHSize();
	uint16_t uwLcd_VSize = uwOSD_GetVSize();
	uint16_t uwOriXStart = pOsdImgInfo->uwXStart, uwOriYStart = pOsdImgInfo->uwYStart;

	if(H_VIEW == tView_Type)
		return;
	pOsdImgInfo->uwXStart += (uwLcd_HSize/2);
	if(QUAD_VIEW == tView_Type)
	{
		pOsdImgFuncPtr(pOsdImgInfo, OSD_QUEUE);
		pOsdImgInfo->uwYStart += (uwLcd_VSize/2);
		pOsdImgFuncPtr(pOsdImgInfo, OSD_QUEUE);
		pOsdImgInfo->uwXStart = uwOriXStart;
	}
	pOsdImgFuncPtr(pOsdImgInfo, OSD_QUEUE);
	pOsdImgInfo->uwXStart = uwOriXStart;
	pOsdImgInfo->uwYStart = uwOriYStart;
	pOsdImgFuncPtr(pOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_DrawCUStatusIcon(void)
{
	OSD_IMG_INFO tCuHsOsdImgInfo, tCuCOsdImgInfo;
	uint32_t ulViewMask_XStart = 0;
	uint16_t uwYStart;
	UI_CamViewType_t tUI_CamViewType = tCamViewSel.tCamViewType;
	UI_CamNum_t tCamNum;

	switch(tUI_CamViewType)
	{
		case SINGLE_VIEW:
		case SCAN_VIEW:
			if(TRUE == tUI_CuSetting.IconSts.ubDrawStsIconFlag)
				break;
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_HDSTATUSMASK, 1, &tCuCOsdImgInfo);
			tOSD_Img1(&tCuCOsdImgInfo, OSD_QUEUE);	
			OSD_Weight(OSD_WEIGHT_6DIV8);
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			break;
		case DUAL_VIEW:
		case QUAD_VIEW:
			if(TRUE == tUI_CuSetting.IconSts.ubDrawStsIconFlag)
				break;
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_QUALSTATUSMASK, 1, &tCuCOsdImgInfo);
			UI_UpdateOsdImg4MultiView(tCamViewSel.tCamViewType, tOSD_Img1, &tCuCOsdImgInfo);
			OSD_Weight(OSD_WEIGHT_6DIV8);
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			break;
		case H_VIEW:
			if(TRUE == tUI_CuSetting.IconSts.ubDrawStsIconFlag)
				break;
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_HVIEWSTATUSMASK, 1, &tCuHsOsdImgInfo);
			tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_HVIEWCSTATUSMASK, 1, &tCuCOsdImgInfo);
			ulViewMask_XStart = tCuHsOsdImgInfo.uwHSize;
			for(tCamNum = CAM1; tCamNum < CAM_4T; tCamNum++)
			{
				if(tUI_CamStatus[tCamNum].ulCAM_ID != INVALID_ID)
				{
					switch(tUI_CamStatus[tCamNum].tCamDispLocation)
					{
						case DISP_H_L:
							tOSD_Img1(&tCuHsOsdImgInfo, OSD_QUEUE);
							break;
						case DISP_H_R:
							tCuHsOsdImgInfo.uwXStart += (uwOSD_GetHSize() - ulViewMask_XStart);
							tOSD_Img1(&tCuHsOsdImgInfo, OSD_QUEUE);
							break;
						case DISP_H_CU:
							tOSD_Img1(&tCuCOsdImgInfo, OSD_QUEUE);
							break;
						case DISP_H_CL:
							uwYStart = tCuCOsdImgInfo.uwYStart;
							tCuCOsdImgInfo.uwYStart += (uwOSD_GetVSize() / 2);
							tOSD_Img1(&tCuCOsdImgInfo, OSD_QUEUE);
							tCuCOsdImgInfo.uwYStart = uwYStart;
							break;
						default:
							continue;
					}
				}
			}
			OSD_Weight(OSD_WEIGHT_6DIV8);
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_UpdateCamStatusOsdImg(OSD_IMG_INFO *pOsdImgInfo, OSD_UPDATE_TYP tUpdateMode, UI_OsdImgFnType_t tOsdImgFnType, UI_DisplayLocation_t tDispLoc)
{
	if( DISP_LOCATION_TYPE_MAX <= tDispLoc )
	{
		printd(DBG_ErrorLvl, "Display Location Error!\n");
		return;
	}
	uint16_t uwLcd_HSize  = uwOSD_GetHSize();
	uint16_t uwLcd_VSize  = uwOSD_GetVSize();
	uint16_t uwXOffset[11] = {[DISP_UPPER_LEFT] = 0,               [DISP_UPPER_RIGHT] = (uwLcd_HSize/2),
	                          [DISP_LOWER_LEFT] = 0, 			   [DISP_LOWER_RIGHT] = (uwLcd_HSize/2),
							  [DISP_LEFT] 	    = 0,			   [DISP_RIGHT] 	  = (uwLcd_HSize/2),
							  [DISP_H_L] 	    = 0, 			   [DISP_H_R] 		  = UI_HVIEW_ICON_XOFFSET,
							  [DISP_H_CU] 	    = 357, 		       [DISP_H_CL] 		  = 357};
	uint16_t uwYOffset[11] = {[DISP_UPPER_LEFT] = 0,               [DISP_UPPER_RIGHT] = 0,
	                          [DISP_LOWER_LEFT] = (uwLcd_VSize/2), [DISP_LOWER_RIGHT] = (uwLcd_VSize/2),
							  [DISP_LEFT] 	    = 0, 		       [DISP_RIGHT] 	  = 0,
							  [DISP_H_L] 	    = 0,  			   [DISP_H_R] 		  = 0,
							  [DISP_H_CU] 	    = 0, 		       [DISP_H_CL] 		  = (uwLcd_VSize/2)};
	uint16_t uwXStart = 0, uwYStart = 0;

	uwXStart = pOsdImgInfo->uwXStart;
	uwYStart = pOsdImgInfo->uwYStart;
	pOsdImgInfo->uwXStart += uwXOffset[tDispLoc];
	pOsdImgInfo->uwYStart += uwYOffset[tDispLoc];
	if(UI_OsdUpdate == tOsdImgFnType)
		tOSD_Img2(pOsdImgInfo, tUpdateMode);
	else if(UI_OsdErase == tOsdImgFnType)
		OSD_EraserImg2(pOsdImgInfo);
	pOsdImgInfo->uwXStart = uwXStart;
	pOsdImgInfo->uwYStart = uwYStart;
}
//------------------------------------------------------------------------------
void UI_ClearCamConnectStatusFlag(void)
{
	UI_CamNum_t tCamNum;

	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		if(pUI_CamConnectFlag[0])
			*(pUI_CamConnectFlag[0]+tCamNum) = FALSE;
		if(pUI_CamConnectFlag[1])
			*(pUI_CamConnectFlag[1]+tCamNum) = FALSE;
	}
}
//------------------------------------------------------------------------------
void UI_RedrawCamConnectStatusIcon(UI_CamNum_t tCamNum)
{
	static OSD_IMG_INFO tCamNumHvOsdImgInfo[CAM_4T];
	static OSD_IMG_INFO tAdoSrcHvOsdImgInfo, tMarkAdoHvOsdImgInfo;
	static OSD_IMG_INFO tCamAntLvlHvOsdImgInfo[6], tCamBatLvlHvOsdImgInfo[6];
	static uint8_t ubUI_RdCamStsOsdImgFlag 	    = FALSE;
	static uint8_t ubUI_CamOnlineFlag[CAM_4T]   = {FALSE, FALSE, FALSE, FALSE};
	static uint8_t ubUI_CamOfflineFlag[CAM_4T]  = {FALSE, FALSE, FALSE, FALSE};
	static uint8_t ubUI_NoSignalOsdFlag[CAM_4T] = {FALSE, FALSE, FALSE, FALSE};
	//! For H View
	uint16_t uwCamNumHvOsdIdx[CAM_4T] = {OSD2IMG_CAM1_H_STSICON, OSD2IMG_CAM2_H_STSICON,
									     OSD2IMG_CAM3_H_STSICON, OSD2IMG_CAM4_H_STSICON};
	UI_DisplayLocation_t tUI_DispLoc, t4TQuadDefuLoc[CAM_4T] = {DISP_UPPER_LEFT, DISP_UPPER_RIGHT, DISP_LOWER_LEFT, DISP_LOWER_RIGHT};
	uint16_t uwAntLvLIdx = ANT_NOSIGNAL, uwBatLvLIdx = BAT_LVL0;

	if(FALSE == ubUI_RdCamStsOsdImgFlag)
	{
		UI_CamNum_t tSelCamNum;

		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ADOSRC_H_STSICON,  1, &tAdoSrcHvOsdImgInfo);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_STSMASK_H_STSICON, 1, &tMarkAdoHvOsdImgInfo);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ANTLVL5_H_STSICON, 6, &tCamAntLvlHvOsdImgInfo);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_BATLVL4_H_STSICON, 6, &tCamBatLvlHvOsdImgInfo);
		for(tSelCamNum = CAM1; tSelCamNum < tUI_CuSetting.ubTotalCamNum; tSelCamNum++)
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwCamNumHvOsdIdx[tSelCamNum], 1, &tCamNumHvOsdImgInfo[tSelCamNum]);
		pUI_CamConnectFlag[0] = &ubUI_CamOnlineFlag[0];
		pUI_CamConnectFlag[1] = &ubUI_CamOfflineFlag[0];
		ubUI_RdCamStsOsdImgFlag = TRUE;
	}
	if((TRUE == tUI_CuSetting.IconSts.ubShowLostLogoFlag) ||
	   (UI_MAINMENU_STATE == tUI_State))
	{
		ubUI_CamOnlineFlag[tCamNum]  = FALSE;
		ubUI_CamOfflineFlag[tCamNum] = FALSE;
		if(UI_MAINMENU_STATE == tUI_State)
			return;
		//! No Signal
		if((DISPLAY_1T1R != tUI_CuSetting.ubTotalCamNum) && (TRUE == ubUI_NoSignalOsdFlag[tCamNum]) &&
		   (UI_RECFILES_SEL_STATE != tUI_State))
			UI_RedrawNoSignalOsdIcon(tCamNum, UI_OsdErase);
		return;
	}
	if((VDO_DISP_TYPE == KNL_DISP_H) && (QUAD_VIEW == tCamViewSel.tCamViewType))
		tUI_DispLoc = t4TQuadDefuLoc[tCamNum];
	else if((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (DUAL_VIEW == tCamViewSel.tCamViewType))
		tUI_DispLoc = (tCamNum == tCamViewSel.tCamViewPool[0])?DISP_LEFT:DISP_RIGHT;
	else
		tUI_DispLoc = ((tCamViewSel.tCamViewType == SINGLE_VIEW) || (tCamViewSel.tCamViewType == SCAN_VIEW))?DISP_UPPER_LEFT:tUI_CamStatus[tCamNum].tCamDispLocation;
	switch(tUI_CamStatus[tCamNum].tCamConnSts)
	{
		case CAM_ONLINE:
			uwAntLvLIdx = tUI_CamStatus[tCamNum].tCamAntLvl;
			uwBatLvLIdx = BAT_LVL4;
			if(TRUE == ubUI_CamOnlineFlag[tCamNum])
				break;
			if(PS_ECO_MODE != tUI_CamStatus[tCamNum].tCamPsMode)
			{
				//! Mask No Signal
				if(TRUE == ubUI_NoSignalOsdFlag[tCamNum])
					UI_RedrawNoSignalOsdIcon(tCamNum, UI_OsdErase);
//				//! ANR
//				if(tUI_CuSetting.tAdoSrcCamNum == tCamNum)
//				{
//					OSD_IMG_INFO tOsdImgInfo;

//					tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_NROFF_H_ICON+tUI_CamStatus[tUI_CuSetting.tAdoSrcCamNum].tCamAnrMode, 1, &tOsdImgInfo);
//					UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
//				}
			}
			//! Camera Number
			UI_UpdateCamStatusOsdImg(&tCamNumHvOsdImgInfo[tCamNum], OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
			//! Audio Source
			if(tUI_CuSetting.tAdoSrcCamNum == tCamNum)
				UI_UpdateCamStatusOsdImg(&tAdoSrcHvOsdImgInfo, OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
			ubUI_NoSignalOsdFlag[tCamNum] 	= FALSE;
			ubUI_CamOnlineFlag[tCamNum]  	= TRUE;
			ubUI_CamOfflineFlag[tCamNum] 	= FALSE;
			break;
		case CAM_OFFLINE:
			if(TRUE == ubUI_CamOfflineFlag[tCamNum])
				return;
//			//! ANR
//			if(tUI_CuSetting.tAdoSrcCamNum == tCamNum)
//			{
//				OSD_IMG_INFO tOsdImgInfo;

//				tOSD_GetOsdImgInfor(1, OSD_IMG2, (tCamViewSel.tCamViewType == H_VIEW)?OSD2IMG_NRMASK_H_ICON:OSD2IMG_NRMASK_ICON, 1, &tOsdImgInfo);
//				UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
//			}
			//! Camera Number
			UI_UpdateCamStatusOsdImg(&tCamNumHvOsdImgInfo[tCamNum], OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
			//! Mask Audio Source
			if(tUI_CuSetting.tAdoSrcCamNum == tCamNum)
				UI_UpdateCamStatusOsdImg(&tMarkAdoHvOsdImgInfo, OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
			//! No Signal
			if(PS_ECO_MODE != tUI_CamStatus[tCamNum].tCamPsMode)
				UI_RedrawNoSignalOsdIcon(tCamNum, UI_OsdUpdate);
			ubUI_NoSignalOsdFlag[tCamNum] 	= TRUE;
			ubUI_CamOfflineFlag[tCamNum] 	= TRUE;
			ubUI_CamOnlineFlag[tCamNum]  	= FALSE;
			break;
		default:
			break;
	}
	if(TRUE == ubUI_PerDebugEn)
		UI_OsdDisplayFrmErrItem(tUI_DispLoc);
	//! Antenna Level
	UI_UpdateCamStatusOsdImg(&tCamAntLvlHvOsdImgInfo[uwAntLvLIdx], OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
	//! Battery Level
	UI_UpdateCamStatusOsdImg(&tCamBatLvlHvOsdImgInfo[uwBatLvLIdx], OSD_UPDATE, UI_OsdUpdate, tUI_DispLoc);
}
//------------------------------------------------------------------------------
void UI_DrawCAMStatusIcon(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	UI_CamNum_t tCamNum, tDrawCamNum;
	UI_CamViewType_t tUI_CamViewType = tCamViewSel.tCamViewType;
	uint8_t ubUI_TotalBuNum = (tCamViewSel.tCamViewType == DUAL_VIEW)?CAM_2T:tUI_CuSetting.ubTotalCamNum;

	switch(tUI_CamViewType)
	{
		case SINGLE_VIEW:
		case SCAN_VIEW:
			if(tUI_CamStatus[tCamViewSel.tCamViewPool[0]].ulCAM_ID != INVALID_ID)
				UI_RedrawCamConnectStatusIcon(tCamViewSel.tCamViewPool[0]);
			if(PS_ECO_MODE == tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamPsMode)
			{
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_ECOSTS_ICON, 1, &tOsdImgInfo);
				UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_QUEUE, UI_OsdUpdate, DISP_UPPER_RIGHT);
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_IMAGE_PAUSE_ICON, 1, &tOsdImgInfo);
				tOsdImgInfo.uwXStart += 180;
				tOsdImgInfo.uwYStart -= 321;
				tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			}
			else
			{
				if((tUI_CamViewType == SCAN_VIEW) && (TRUE == (*(pUI_CamConnectFlag[0]+tCamViewSel.tCamViewPool[0]))))
				{
					tOsdImgInfo.uwXStart = 375;
					tOsdImgInfo.uwYStart = 262;
					tOsdImgInfo.uwHSize  = 260;
					tOsdImgInfo.uwVSize  = 80;
					OSD_EraserImg2(&tOsdImgInfo);
				}
			}
			break;
		case DUAL_VIEW:
		case QUAD_VIEW:
		case H_VIEW:
			for(tCamNum = CAM1; tCamNum < ubUI_TotalBuNum; tCamNum++)
			{
				tDrawCamNum = tCamNum;
				if((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (tCamViewSel.tCamViewType == DUAL_VIEW))
					tDrawCamNum = (tCamNum == CAM1)?tCamViewSel.tCamViewPool[0]:tCamViewSel.tCamViewPool[1];
				if(tUI_CamStatus[tDrawCamNum].ulCAM_ID != INVALID_ID)
					UI_RedrawCamConnectStatusIcon(tDrawCamNum);
				if(PS_ECO_MODE == tUI_CamStatus[tDrawCamNum].tCamPsMode)
				{
					UI_DisplayLocation_t tUI_DispLoc, t4TQuadDefuLoc[CAM_4T] = {DISP_UPPER_LEFT, DISP_UPPER_RIGHT, DISP_LOWER_LEFT, DISP_LOWER_RIGHT};

					tUI_DispLoc = (DUAL_VIEW == tCamViewSel.tCamViewType)?((tDrawCamNum == tCamViewSel.tCamViewPool[0])?DISP_LEFT:DISP_RIGHT):tUI_CamStatus[tDrawCamNum].tCamDispLocation;
					tOSD_GetOsdImgInfor(1, OSD_IMG2, (H_VIEW == tUI_CamViewType)?OSD2IMG_ECOSTS_H_ICON:OSD2IMG_ECOSTS_ICON, 1, &tOsdImgInfo);
					UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_QUEUE, UI_OsdUpdate, tUI_DispLoc);
					switch(tUI_CamViewType)
					{
						case H_VIEW:
							tOSD_GetOsdImgInfor(1, OSD_IMG2, ((DISP_H_L == tUI_DispLoc) || (DISP_H_R == tUI_DispLoc))?OSD2IMG_IMGPAUSE_HS_ICON:OSD2IMG_IMGPAUSE_C_ICON, 1, &tOsdImgInfo);
							tOsdImgInfo.uwXStart += (DISP_H_R == tUI_DispLoc)?UI_HVIEW_ICON_XOFFSET:0;
							tOsdImgInfo.uwYStart += (DISP_H_CL == tUI_DispLoc)?(uwOSD_GetVSize() / 2):0;						
							tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
							break;
						default:
							tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_IMGPAUSE_C_ICON, 1, &tOsdImgInfo);
							tOsdImgInfo.uwXStart = 210;
							tOsdImgInfo.uwYStart = (QUAD_VIEW == tUI_CamViewType)?110:260;
							if((VDO_DISP_TYPE == KNL_DISP_H) && (QUAD_VIEW == tCamViewSel.tCamViewType))
								tUI_DispLoc = t4TQuadDefuLoc[tCamNum];
							UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_UPDATE, UI_OsdUpdate, tUI_DispLoc);		
							break;
					}
				}
			}
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_RemoveLostLinkLogo(void)
{
	tUI_CuSetting.IconSts.ubShowLostLogoFlag = FALSE;
}
//------------------------------------------------------------------------------
void UI_ShowLostLinkLogo(uint16_t *pThreadCnt)
{
//	UI_CamNum_t tCamNum;
	uint16_t uwUI_LostPeriod = (FALSE == ubUI_ResetPeriodFlag)?(UI_SHOWLOSTLOGO_PERIOD * 2):UI_SHOWLOSTLOGO_PERIOD;

//	if(TRUE == ubUI_ResetPeriodFlag)
//	{
//		switch(tUI_CuSetting.tPsMode)
//		{
//			case PS_VOX_MODE:
//				UI_DisableVox();
//				break;
//			case PS_ADOONLY_MODE:
//				UI_DisableCuAdoOnlyMode();
//				break;
//			default:
//				break;
//		}
//	}
//	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
//	{
//		if(PS_ECO_MODE == tUI_CamStatus[tCamNum].tCamPsMode)
//		{
//			if((GLB->LCD_FUNC_DIS == 1) ||
//			   (TRUE == ubUI_StopUpdateStsBarFlag))
//				return;
//			UI_DrawCUStatusIcon();
//			UI_DrawCAMStatusIcon();
//			return;
//		}
//	}
	if((FALSE == tUI_CuSetting.IconSts.ubShowLostLogoFlag) && (*pThreadCnt == uwUI_LostPeriod))
	{
		UI_CamNum_t tCamNum;

		tUI_CuSetting.IconSts.ubShowLostLogoFlag = TRUE;
		ubUI_ResetPeriodFlag = TRUE;
		if(TRUE == ubUI_StopUpdateStsBarFlag)
			return;
		switch(tUI_State)
		{
			case UI_PHOTOPLAYLIST_STATE:
			case UI_PAIRING_STATE:
				return;
			case UI_MAINMENU_STATE:
			case UI_SUBSUBSUBMENU_STATE:
			case UI_RECFOLDER_SEL_STATE:
			case UI_RECFILES_SEL_STATE:
			case UI_SDCARDFMT_STATE:
				break;
			case UI_SUBMENU_STATE:
			case UI_SUBSUBMENU_STATE:
				if(FALSE == ubUI_FastStateFlag)
					break;
			default:
			{
				for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
					UI_RedrawCamConnectStatusIcon(tCamNum);
				UI_ClearOsdImage();
				tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
				tUI_State = UI_DISPLAY_STATE;
				break;
			}
		}
		tLCD_JpegDecodeDisable();
		OSD_LogoJpeg(OSDLOGO_LOSTLINK);
	}
}
//------------------------------------------------------------------------------
void UI_RedrawNoSignalOsdIcon(UI_CamNum_t tCamNum, UI_OsdImgFnType_t tOsdImgFnType)
{
	OSD_IMG_INFO tOsdImgInfo;
	UI_DisplayLocation_t tUI_DispLoc, t4TQuadDefuLoc[CAM_4T] = {DISP_UPPER_LEFT, DISP_UPPER_RIGHT, DISP_LOWER_LEFT, DISP_LOWER_RIGHT};

	switch(tCamViewSel.tCamViewType)
	{
		case H_VIEW:
		{
			uint16_t uwHvNoSignOsdImgIdx;
			uint16_t uwHvXOffset, uwHvYOffset;

			tUI_DispLoc = tUI_CamStatus[tCamNum].tCamDispLocation;
			uwHvNoSignOsdImgIdx = ((DISP_H_L == tUI_DispLoc) || (DISP_H_R == tUI_DispLoc))?OSD2IMG_NOSIGNAL_HS_STSICON:OSD2IMG_NOSIGNAL_C_STSICON;
			uwHvXOffset = (DISP_H_R == tUI_DispLoc)?UI_HVIEW_ICON_XOFFSET:0;
			uwHvYOffset = (DISP_H_CL == tUI_DispLoc)?(uwOSD_GetVSize()/2):0;
			tOSD_GetOsdImgInfor(1, OSD_IMG2, uwHvNoSignOsdImgIdx, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart += uwHvXOffset;
			tOsdImgInfo.uwYStart += uwHvYOffset;
			if(UI_OsdUpdate == tOsdImgFnType)
				tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
			else if(UI_OsdErase == tOsdImgFnType)
				OSD_EraserImg2(&tOsdImgInfo);
			break;
		}
		default:
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_NOSIGNAL_C_STSICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart = ((tCamViewSel.tCamViewType == SINGLE_VIEW) || (tCamViewSel.tCamViewType == SCAN_VIEW))?375:125;
			tOsdImgInfo.uwYStart = (tCamViewSel.tCamViewType == QUAD_VIEW)?112:262;
			if((VDO_DISP_TYPE == KNL_DISP_H) && (QUAD_VIEW == tCamViewSel.tCamViewType))
				tUI_DispLoc = t4TQuadDefuLoc[tCamNum];
			else
				tUI_DispLoc = (tCamViewSel.tCamViewType == SCAN_VIEW)?DISP_H_L:(tCamViewSel.tCamViewType == SINGLE_VIEW)?DISP_UPPER_LEFT:
							  ((DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum) && (tCamViewSel.tCamViewType == DUAL_VIEW))?((tCamNum == tCamViewSel.tCamViewPool[0])?DISP_LEFT:DISP_RIGHT):tUI_CamStatus[tCamNum].tCamDispLocation;
			UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_QUEUE, tOsdImgFnType, tUI_DispLoc);
			break;
	}
}
//------------------------------------------------------------------------------
void UI_ClearStatusBarOsdIcon(void)
{
	OSD_IMG_INFO tOsdImgInfo = {0};

	if(FALSE == tUI_CuSetting.IconSts.ubDrawStsIconFlag)
		return;

	tOsdImgInfo.uwHSize = uwOSD_GetHSize();
	tOsdImgInfo.uwVSize = 50;
	OSD_EraserImg1(&tOsdImgInfo);
	if(DISPLAY_4T1R == tUI_CuSetting.ubTotalCamNum)
	{
		tOsdImgInfo.uwYStart += (uwOSD_GetVSize() / 2);
		OSD_EraserImg1(&tOsdImgInfo);
	}
	tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
}
//------------------------------------------------------------------------------
void UI_RedrawStatusBar(uint16_t *pThreadCnt)
{
	if(TRUE == ubUI_StopUpdateStsBarFlag)
		return;
	if(LCD_JPEG_ENABLE == tLCD_GetJpegDecoderStatus())
	{
		*pThreadCnt = (UI_UPDATESTS_PERIOD - 1);
		return;
	}
	if((*pThreadCnt % UI_UPDATESTS_PERIOD) == 0)
	{
		UI_DrawCUStatusIcon();
		UI_DrawCAMStatusIcon();
	}
	if(TRUE == ubUI_ShowTimeFlag)
		UI_ShowSysTime();
}
//------------------------------------------------------------------------------
void UI_ChangeBuPsModeToNormalMode(UI_CamNum_t tPS_CamNum)
{
	OSD_IMG_INFO tOsdImgInfo;
	UI_DisplayLocation_t tUI_DispLoc, t4TQuadDefuLoc[CAM_4T] = {DISP_UPPER_LEFT, DISP_UPPER_RIGHT, DISP_LOWER_LEFT, DISP_LOWER_RIGHT};

	tUI_DispLoc = (tCamViewSel.tCamViewType == SINGLE_VIEW)?DISP_UPPER_RIGHT:
	              (DUAL_VIEW == tCamViewSel.tCamViewType)?((tPS_CamNum == tCamViewSel.tCamViewPool[0])?DISP_LEFT:DISP_RIGHT):tUI_CamStatus[tPS_CamNum].tCamDispLocation;
	if(tCamViewSel.tCamViewType != SCAN_VIEW)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, (tCamViewSel.tCamViewType == H_VIEW)?OSD2IMG_NRMASK_H_ICON:OSD2IMG_NRMASK_ICON, 1, &tOsdImgInfo);
		UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_UPDATE, UI_OsdUpdate, tUI_DispLoc);
		switch(tCamViewSel.tCamViewType)
		{
			case H_VIEW:
				tOSD_GetOsdImgInfor(1, OSD_IMG2, ((DISP_H_L == tUI_DispLoc) || (DISP_H_R == tUI_DispLoc))?OSD2IMG_IMGPAUSE_HS_ICON:OSD2IMG_IMGPAUSE_C_ICON, 1, &tOsdImgInfo);
				tOsdImgInfo.uwXStart += (DISP_H_R == tUI_DispLoc)?UI_HVIEW_ICON_XOFFSET:0;
				tOsdImgInfo.uwYStart += (DISP_H_CL == tUI_DispLoc)?(uwOSD_GetVSize() / 2):0;
				OSD_EraserImg2(&tOsdImgInfo);
				break;
			default:
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_IMGPAUSE_C_ICON, 1, &tOsdImgInfo);
				tOsdImgInfo.uwXStart = (SINGLE_VIEW == tCamViewSel.tCamViewType)?460:210;
				tOsdImgInfo.uwYStart = (QUAD_VIEW == tCamViewSel.tCamViewType)?110:260;
				if((VDO_DISP_TYPE == KNL_DISP_H) && (QUAD_VIEW == tCamViewSel.tCamViewType))
					tUI_DispLoc = t4TQuadDefuLoc[tPS_CamNum];
				UI_UpdateCamStatusOsdImg(&tOsdImgInfo, OSD_UPDATE, UI_OsdErase, tUI_DispLoc);
				break;
		}
	}
	if(pUI_CamConnectFlag[0])
		*(pUI_CamConnectFlag[0]+tPS_CamNum) = FALSE;
	if(pUI_CamConnectFlag[1])
		*(pUI_CamConnectFlag[1]+tPS_CamNum) = FALSE;
	tUI_CamStatus[tPS_CamNum].tCamPsMode = POWER_NORMAL_MODE;
	UI_UpdateDevStatusInfo();
}
//------------------------------------------------------------------------------
void UI_ReportCamConnectionStatus(void *pvConnectionSts)
{
	uint8_t *pCamConnSts = (uint8_t *)pvConnectionSts;
	UI_CamNum_t tCamNum;
	UI_PerMap2AntLvl_t tAntMap[] =
	{
		{ANT_NOSIGNAL, 		 10},
		{ANT_SIGNALLVL1, 	 20},
		{ANT_SIGNALLVL2, 	 40},
		{ANT_SIGNALLVL3, 	 60},
		{ANT_SIGNALLVL4, 	 80},
		{ANT_SIGNALLVL5, 	100},
	};
	uint8_t ubUI_AntLvlCnt = sizeof tAntMap / sizeof(UI_PerMap2AntLvl_t), ubIdx;
	static uint8_t ubUI_PsStsFlag = FALSE;
	static uint32_t ulUI_EcoStsCnt[CAM_4T] = {0, 0, 0, 0};

	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		tUI_CamStatus[tCamNum].tCamConnSts 	= (pCamConnSts[APP_GetSTANumMappingTable(tCamNum)->tKNL_StaNum] == rLINK)?CAM_ONLINE:CAM_OFFLINE;
		if(PS_ECO_MODE == tUI_CamStatus[tCamNum].tCamPsMode)
		{
			switch(tUI_CamStatus[tCamNum].tCamConnSts)
			{
				case CAM_ONLINE:
					if(TRUE == ulUI_MonitorPsFlag[tCamNum])
					{
						APP_EventMsg_t tUI_PsMessage = {0};

						tUI_PsMessage.ubAPP_Event 	   = APP_POWERSAVE_EVENT;
						tUI_PsMessage.ubAPP_Message[0] = 4;		//! Message Length
						tUI_PsMessage.ubAPP_Message[1] = PS_ECO_MODE;
						tUI_PsMessage.ubAPP_Message[2] = FALSE;
						tUI_PsMessage.ubAPP_Message[3] = tCamNum;
						tUI_PsMessage.ubAPP_Message[4] = TRUE;
						UI_SendMessageToAPP(&tUI_PsMessage);
						UI_ChangeBuPsModeToNormalMode(tCamNum);
						ulUI_MonitorPsFlag[tCamNum] = FALSE;
					}
					else
					{
					#define	UI_CHKBUECOSTS_PERIOD (2000 / UI_TASK_PERIOD)
						if(++ulUI_EcoStsCnt[tCamNum] > UI_CHKBUECOSTS_PERIOD)
						{
							ulUI_EcoStsCnt[tCamNum] = 0;
							UI_ChangeBuPsModeToNormalMode(tCamNum);
						}
					}
					break;
				case CAM_OFFLINE:
					if(FALSE == ulUI_MonitorPsFlag[tCamNum])
					{
						ulUI_EcoStsCnt[tCamNum] = 0;
						ulUI_MonitorPsFlag[tCamNum] = TRUE;
					}
					tUI_CamStatus[tCamNum].tCamConnSts = CAM_ONLINE;
					if(FALSE == ubUI_PsStsFlag)
					{
						tLCD_JpegDecodeDisable();
						UI_DrawCUStatusIcon();
						UI_DrawCAMStatusIcon();
						ubUI_PsStsFlag = TRUE;
					}
					continue;
				default:
					break;
			}
		}
		else
			ulUI_EcoStsCnt[tCamNum] = 0;
		tUI_CamStatus[tCamNum].tCamAntLvl = ANT_NOSIGNAL;
		printd(DBG_Debug3Lvl, "PER: %d\n", pCamConnSts[(APP_GetSTANumMappingTable(tCamNum)->tKNL_StaNum) + 4]);
		for(ubIdx = 0; ubIdx < ubUI_AntLvlCnt; ubIdx++)
		{
			if((pCamConnSts[(APP_GetSTANumMappingTable(tCamNum)->tKNL_StaNum) + 4]) <= tAntMap[ubIdx].ubPerValue)
			{
				tUI_CamStatus[tCamNum].tCamAntLvl = tAntMap[ubIdx].tAntLvl;
				break;
			}
		}
	}
}
//------------------------------------------------------------------------------
void UI_UpdateCamStatus(UI_CamNum_t tCamNum, void *pvStatus)
{
//	uint8_t *pUI_BuSts = (uint8_t *)pvStatus;

//	if(tCamNum > CAM4)
//		return;

//	tUI_CamStatus[tCamNum].tCamBatLvl = pUI_BuSts[0];
}
//------------------------------------------------------------------------------
void UI_LeftArrowLongKey(void)
{
	OSD_IMG_INFO tOsdImgInfo;
	UI_VdoModeList_t tVdoModeList, tVdoModeHL;

	if(UI_DISPLAY_STATE != tUI_State)
		return;

	tVdoModeHL = (UI_PHOTOCAP_MODE == tUI_CuSetting.tVdoMode)?UI_VDOPHOTO_MODE:
	             (REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode)?UI_VDORECLOOP_MODE:
	             (REC_MANUAL  == tUI_CuSetting.RecInfo.tREC_Mode)?UI_VDORECMANU_MODE:UI_VDORECTRIG_MODE;
	for(tVdoModeList = UI_VDORECLOOP_MODE; tVdoModeList < UI_VDOMODELIST_MAX; tVdoModeList++)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_RECLOOPMODENOR_ICON+(tVdoModeList*2)+((tVdoModeList == tVdoModeHL)?UI_ICON_HIGHLIGHT:0)), 1, &tOsdImgInfo);
		tOSD_Img2(&tOsdImgInfo, ((tVdoModeList+1) == UI_VDOMODELIST_MAX)?OSD_UPDATE:OSD_QUEUE);
	}
	tUI_State = UI_SET_VDOMODE_STATE;
}
//------------------------------------------------------------------------------
void UI_RightArrowLongKey(void)
{
	if(UI_DISPLAY_STATE != tUI_State)
		return;
	if(TRUE == ubUI_ShowTimeFlag)
	{
		OSD_IMG_INFO tOsdImgInfo;

		ubUI_ShowTimeFlag = FALSE;
		tOsdImgInfo.uwXStart = 670;
		tOsdImgInfo.uwYStart = 980;
		tOsdImgInfo.uwHSize  = 50;
		tOsdImgInfo.uwVSize  = 300;
		OSD_EraserImg2(&tOsdImgInfo);
		return;
	}
	ubUI_ShowTimeFlag = TRUE;
}
//------------------------------------------------------------------------------
void UI_ShowSysTime(void)
{
}
//------------------------------------------------------------------------------
void UI_UnBindCam(UI_CamNum_t tUI_DelCam)
{
	APP_EventMsg_t tUI_UnindBuMsg = {0};

	if(INVALID_ID == tUI_CamStatus[tUI_DelCam].ulCAM_ID)
		return;
	tUI_CamStatus[tUI_DelCam].ulCAM_ID 	  = INVALID_ID;
	tUI_CamStatus[tUI_DelCam].tCamConnSts = CAM_OFFLINE;
	tUI_CuSetting.ubPairedCamNum -= (tUI_CuSetting.ubPairedCamNum == 0)?0:1;
	UI_ResetDevSetting(tUI_DelCam);
	UI_UpdateDevStatusInfo();
	tUI_UnindBuMsg.ubAPP_Event 		= APP_UNBIND_CAM_EVENT;
	tUI_UnindBuMsg.ubAPP_Message[0] = 1;		//! Message Length
	tUI_UnindBuMsg.ubAPP_Message[1] = tUI_DelCam;
	UI_SendMessageToAPP(&tUI_UnindBuMsg);
}
//------------------------------------------------------------------------------
void UI_VoxTrigger(UI_CamNum_t tCamNum, void *pvTrig)
{
	if(tCamNum > CAM4)
		return;

	if(PS_VOX_MODE == tUI_CuSetting.tPsMode)
		UI_DisableVox();
}
//------------------------------------------------------------------------------
void UI_EnableVox(void)
{
	APP_EventMsg_t tUI_PsMessage = {0};

	LCDBL_ENABLE(UI_DISABLE);
	tUI_PsMessage.ubAPP_Event 	   = APP_POWERSAVE_EVENT;
	tUI_PsMessage.ubAPP_Message[0] = 2;		//! Message Length
	tUI_PsMessage.ubAPP_Message[1] = PS_VOX_MODE;
	tUI_PsMessage.ubAPP_Message[2] = TRUE;
	UI_SendMessageToAPP(&tUI_PsMessage);
	tUI_CuSetting.tPsMode = PS_VOX_MODE;
	UI_UpdateDevStatusInfo();
}
//------------------------------------------------------------------------------
void UI_DisableVox(void)
{
	APP_EventMsg_t tUI_PsMessage = {0};
	UI_CUReqCmd_t tPsCmd;
	UI_CamNum_t tCamNum;

	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		if(PS_ECO_MODE == tUI_CamStatus[tCamNum].tCamPsMode)
			continue;
		tUI_CamStatus[tCamNum].tCamPsMode = POWER_NORMAL_MODE;
		if(CAM_OFFLINE == tUI_CamStatus[tCamNum].tCamConnSts)
			continue;
		tPsCmd.tDS_CamNum 				= tCamNum;
		tPsCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
		tPsCmd.ubCmd[UI_SETTING_ITEM]   = UI_VOXMODE_SETTING;
		tPsCmd.ubCmd[UI_SETTING_DATA]   = POWER_NORMAL_MODE;
		tPsCmd.ubCmd_Len  				= 3;
		if(UI_SendRequestToCAM(osThreadGetId(), &tPsCmd) != rUI_SUCCESS)
			printd(DBG_ErrorLvl, "CAM%d:Disable VOX Notify Fail !\n", tCamNum);
	}
	tUI_PsMessage.ubAPP_Event 	   = APP_POWERSAVE_EVENT;
	tUI_PsMessage.ubAPP_Message[0] = 2;		//! Message Length
	tUI_PsMessage.ubAPP_Message[1] = PS_VOX_MODE;
	tUI_PsMessage.ubAPP_Message[2] = FALSE;
	UI_SendMessageToAPP(&tUI_PsMessage);
	tUI_CuSetting.tPsMode = POWER_NORMAL_MODE;
	UI_UpdateDevStatusInfo();
	tUI_State = UI_DISPLAY_STATE;
}
//------------------------------------------------------------------------------
void UI_DisableCuAdoOnlyMode(void)
{
	APP_EventMsg_t tUI_PsMessage = {0};

	UI_DisableScanMode();
	UI_ClearStatusBarOsdIcon();
	UI_ClearCamConnectStatusFlag();
	tUI_PsMessage.ubAPP_Event 	   = APP_POWERSAVE_EVENT;
	tUI_PsMessage.ubAPP_Message[0] = 2;		//! Message Length
	tUI_PsMessage.ubAPP_Message[1] = PS_ADOONLY_MODE;
	tUI_PsMessage.ubAPP_Message[2] = FALSE;
	UI_SendMessageToAPP(&tUI_PsMessage);
	tUI_CuSetting.tPsMode = POWER_NORMAL_MODE;
	tUI_State = UI_DISPLAY_STATE;
	switch(tCamViewSel.tCamViewType)
	{
		case SINGLE_VIEW:
			if(tCamViewSel.tCamViewPool[0] != tUI_CuSetting.tAdoSrcCamNum)
				UI_SwitchAudioSource(tCamViewSel.tCamViewPool[0]);
			if(SINGLE_VIEW == tCamViewSel.tCamViewType)
				break;
			UI_EnableScanMode();
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_MDTrigger(UI_CamNum_t tCamNum, void *pvTrig)
{
}
//------------------------------------------------------------------------------
void UI_VoiceTrigger(UI_CamNum_t tCamNum, void *pvTrig)
{
	if(DISPLAY_1T1R == tUI_CuSetting.ubTotalCamNum)
		return;

	if(SCAN_VIEW == tCamViewSel.tCamViewType)
		UI_DisableScanMode();
//	if(PS_VOX_MODE == tUI_CuSetting.tPsMode)
//	{
//		UI_DisableVox();
//		osDelay(50);
//	}
	tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
	UI_ClearStatusBarOsdIcon();
	UI_ClearCamConnectStatusFlag();
	tUI_CamNumSel = tCamViewSel.tCamViewPool[0];
	tCamViewSel.tCamViewType = SINGLE_VIEW;
	tCamViewSel.tCamViewPool[0] = tCamNum;
	UI_SwitchCameraSource();	
	tUI_State = UI_DISPLAY_STATE;
}
//------------------------------------------------------------------------------
UI_Result_t UI_SendRequestToCAM(osThreadId thread_id, UI_CUReqCmd_t *ptReqCmd)
{
	UI_Result_t tReq_Result = rUI_SUCCESS;
	osEvent tReq_Event;
	APP_StaNumMap_t *pUI_CamNumMap = APP_GetSTANumMappingTable(ptReqCmd->tDS_CamNum);
	uint8_t ubUI_TwcRetry = 5;

	tosUI_Notify.thread_id = thread_id;
	tosUI_Notify.iSignals  = osUI_SIGNALS;
	while(--ubUI_TwcRetry)
	{
		if(tTWC_Send(pUI_CamNumMap->tTWC_StaNum, TWC_UI_SETTING, ptReqCmd->ubCmd, ptReqCmd->ubCmd_Len, 10) == TWC_SUCCESS)
			break;
		osDelay(10);
	}
	if(!ubUI_TwcRetry)
	{
		tTWC_StopTwcSend(pUI_CamNumMap->tTWC_StaNum, TWC_UI_SETTING);
		tosUI_Notify.thread_id = NULL;
		return rUI_FAIL;
	}
	if(tosUI_Notify.thread_id != NULL)
	{
		tReq_Event = osSignalWait(tosUI_Notify.iSignals, UI_TWC_TIMEOUT);
		tReq_Result = (tReq_Event.status == osEventSignal)?(tReq_Event.value.signals == tosUI_Notify.iSignals)?tosUI_Notify.tReportSts:rUI_FAIL:rUI_FAIL;
		tTWC_StopTwcSend(pUI_CamNumMap->tTWC_StaNum, TWC_UI_SETTING);
		tosUI_Notify.thread_id  = NULL;
		tosUI_Notify.iSignals   = NULL;
		tosUI_Notify.tReportSts = rUI_SUCCESS;
	}
	return tReq_Result;
}
//------------------------------------------------------------------------------
void UI_RecvCamResponse(TWC_TAG tRecv_StaNum, TWC_STATUS tStatus)
{
	if(NULL == tosUI_Notify.thread_id)
		return;
	tosUI_Notify.tReportSts = (tStatus == TWC_SUCCESS)?rUI_SUCCESS:rUI_FAIL;
	if(osSignalSet(tosUI_Notify.thread_id, osUI_SIGNALS) != osOK)
		printd(DBG_ErrorLvl, "UI thread notify fail !\n");
}
//------------------------------------------------------------------------------
void UI_RecvCamRequest(TWC_TAG tRecv_StaNum, uint8_t *pTwc_Data)
{
	switch(pTwc_Data[UI_TWC_TYPE])
	{
		case UI_REPORT:
		{
			UI_CamNum_t tCamNum = NO_CAM;

			APP_TwcTagMap2CamNum(tRecv_StaNum, tCamNum);
			if(tUiReportMap2Func[pTwc_Data[UI_REPORT_ITEM]].pvAction)
				tUiReportMap2Func[pTwc_Data[UI_REPORT_ITEM]].pvAction(tCamNum, (uint8_t *)(&pTwc_Data[UI_REPORT_DATA]));
			break;
		}
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_ResetDevSetting(UI_CamNum_t tCamNum)
{
	ulUI_MonitorPsFlag[tCamNum] = FALSE;
	tUI_CamStatus[tCamNum].tCamConnSts = CAM_OFFLINE;
	tUI_CamStatus[tCamNum].tCamPsMode = POWER_NORMAL_MODE;
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamAnrMode,  		CAMSET_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCam3DNRMode, 		CAMSET_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamvLDCMode, 		CAMSET_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamAecMode,  		CAMSET_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamDisMode,  		CAMSET_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamFlicker, 		CAMFLICKER_50HZ);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamCbrMode,  		CAMSET_ON);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamCondenseMode,  CAMSET_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamColorParam.ubColorBL, 		 	64);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamColorParam.ubColorContrast,    64);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamColorParam.ubColorSaturation, 	64);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamColorParam.ubColorHue, 		64);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tREC_Mode, 		REC_MANUAL);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tREC_Resolution, 	RECRES_HD);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tPHOTO_Func, 		PHOTOFUNC_OFF);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tPHOTO_Resolution, PHOTORES_3M);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamImgFlip, CAMIMGFLIP_DISABLE);
	UI_CLEAR_CAMSETTINGTODEFU(tUI_CamStatus[tCamNum].tCamImgMirror, CAMIMGMIRROR_DISABLE);
}
//------------------------------------------------------------------------------
void UI_LoadDevStatusInfo(void)
{
	uint32_t ulUI_SFAddr = pSF_Info->ulSize - (UI_SF_START_SECTOR * pSF_Info->ulSecSize);
	UI_DeviceStatusInfo_t tUI_DevStsInfo = {{0}, {0}, {0}, {0}};
	UI_CamNum_t tCamNum;

	SF_Read(ulUI_SFAddr, sizeof(UI_DeviceStatusInfo_t), (uint8_t *)&tUI_DevStsInfo);
	memcpy(tUI_CamStatus, tUI_DevStsInfo.tCAM_StatusInfo, (CAM_4T * sizeof(UI_CamStatus_t)));
	memcpy(&tUI_CuSetting, &tUI_DevStsInfo.tCU_SettingInfo, sizeof(UI_CUSetting_t));
	printd(DBG_InfoLvl, "UI TAG:%s\n",tUI_DevStsInfo.cbUI_DevStsTag);
	printd(DBG_InfoLvl, "UI VER:%s\n",tUI_DevStsInfo.cbUI_FwVersion);
	if((strncmp(tUI_DevStsInfo.cbUI_DevStsTag, SF_AP_UI_SECTOR_TAG, sizeof(tUI_DevStsInfo.cbUI_DevStsTag) - 1)) ||
	   (strncmp(tUI_DevStsInfo.cbUI_FwVersion, SN937XX_FW_VERSION,  sizeof(tUI_DevStsInfo.cbUI_FwVersion) - 1)))
	{
		printd(DBG_ErrorLvl, "UI Default Setting !\n");
		for(tCamNum = CAM1; tCamNum < CAM_4T; tCamNum++)
		{
			memset(&tUI_CamStatus[tCamNum], 0xFF, sizeof(UI_CamStatus_t));
			tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamNum] = NO_CAM;
		}
		memset(&tUI_CuSetting, 0xFF, sizeof(UI_CUSetting_t));
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.tSysCalendar.uwYear, 2018);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.tSysCalendar.ubMonth,   1);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.tSysCalendar.ubDate,    1);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.tSysCalendar.ubHour,    0);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.tSysCalendar.ubMin,     0);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.tSysCalendar.ubSec,     0);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.RecInfo.tREC_Mode, REC_OFF);
		UI_CLEAR_CALENDAR_TODEFU(tUI_CuSetting.RecInfo.tREC_Time, RECTIME_5MIN);
        REC_TimeSet(0,300);
		tUI_CuSetting.tVdoMode = UI_PHOTOCAP_MODE;
	}
	tUI_CuSetting.ubTotalCamNum 			 = DISPLAY_MODE;
	tUI_CuSetting.tAdoSrcCamNum				 = (tUI_CuSetting.tAdoSrcCamNum > CAM4)?CAM1:tUI_CuSetting.tAdoSrcCamNum;
	tUI_CuSetting.BriLvL.tBL_UpdateLvL		 = BL_LVL5;
	tUI_CuSetting.VolLvL.tVOL_UpdateLvL		 = VOL_LVL3;
	tUI_CuSetting.IconSts.ubDrawStsIconFlag  = FALSE;
	tUI_CuSetting.IconSts.ubRdPairIconFlag   = FALSE;
	tUI_CuSetting.IconSts.ubClearThdCntFlag	 = FALSE;
	tUI_CuSetting.IconSts.ubShowLostLogoFlag = FALSE;
	tUI_CuSetting.IconSts.ubDrawMdTrigFlag 	 = FALSE;
	tUI_CuSetting.ubPairedCamNum			 = 0;
	tUI_CuSetting.tCamsBwMode				 = (DISPLAY_MODE == DISPLAY_1T1R)?CAMS_1T30_BWMODE:(DISPLAY_MODE == DISPLAY_2T1R)?CAMS_2T_BWMODE:CAMS_4T_BWMODE;
	tUI_CuSetting.tLLMode					 = LLATYM_OFF;
	UI_CHK_CUSYS(tUI_CuSetting.ubAEC_Mode, AECFUNC_MAX, AECFUNC_OFF);
	UI_CHK_CUSYS(tUI_CuSetting.ubCCA_Mode, CCAMODE_MAX, CCAFUNC_OFF);
	UI_CHK_CUSYS(tUI_CuSetting.tPsMode, POWER_NORMAL_MODE, POWER_NORMAL_MODE);
	UI_CHK_CUSYS(tUI_CuSetting.RecInfo.tREC_Mode, REC_RECMODE_MAX, REC_OFF);
	UI_CHK_CUSYS(tUI_CuSetting.RecInfo.tREC_Time, RECTIME_MAX, RECTIME_5MIN);
	UI_CHK_CUSYS(tUI_CuSetting.tVdoMode, UI_VDOMODE_MAX, UI_PHOTOCAP_MODE);
	UI_CHK_CUSYS(tUI_CuSetting.tCamsBwMode, CAMS_4T_BWMODE, CAMS_4T_BWMODE);
	UI_CHK_CUSYS(tUI_CuSetting.AutoScan.ubScanDuty, 45, 5);
	if(UI_PHOTOCAP_MODE == tUI_CuSetting.tVdoMode)
		tUI_CuSetting.RecInfo.tREC_Mode = REC_OFF;

//	if(PS_WOR_MODE == tUI_CuSetting.tPsMode)
//	{
//		ulUI_LogoIndex = OSDLOGO_WORBOOT;
//		tUI_CuSetting.tPsMode = POWER_NORMAL_MODE;
//		UI_UpdateDevStatusInfo();
//	}

    if(tUI_CuSetting.RecInfo.tREC_Time == RECTIME_1MIN)
        REC_TimeSet(0,60);
    else if(tUI_CuSetting.RecInfo.tREC_Time == RECTIME_3MIN)
        REC_TimeSet(0,180);
    else if(tUI_CuSetting.RecInfo.tREC_Time == RECTIME_5MIN)
        REC_TimeSet(0,300);

	for(tCamNum = CAM1; tCamNum < CAM_4T; tCamNum++)
	{
		if((strncmp(tUI_DevStsInfo.cbUI_DevStsTag, SF_AP_UI_SECTOR_TAG, sizeof(tUI_DevStsInfo.cbUI_DevStsTag) - 1) == 0) &&
		   (strncmp(tUI_DevStsInfo.cbUI_FwVersion, SN937XX_FW_VERSION, sizeof(tUI_DevStsInfo.cbUI_FwVersion) - 1) == 0))
		{
			ulUI_MonitorPsFlag[tCamNum]   = FALSE;
			tUI_CamStatus[tCamNum].tCamConnSts = CAM_ONLINE;
			if(tCamNum >= tUI_CuSetting.ubTotalCamNum)
			{
				tUI_CamStatus[tCamNum].ulCAM_ID = INVALID_ID;
				tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamNum] = NO_CAM;
			}
			if(INVALID_ID != tUI_CamStatus[tCamNum].ulCAM_ID)
				tUI_CuSetting.ubPairedCamNum += 1;
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCamAnrMode,  		CAMSET_OFF);
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCam3DNRMode, 		CAMSET_OFF);
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCamvLDCMode, 		CAMSET_OFF);
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCamAecMode,  		CAMSET_OFF);
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCamDisMode,  		CAMSET_OFF);
			UI_CHK_CAMFLICKER(tUI_CamStatus[tCamNum].tCamFlicker);
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCamCbrMode,  		CAMSET_ON);
			UI_CHK_CAMSFUNCS(tUI_CamStatus[tCamNum].tCamCondenseMode,   CAMSET_OFF);
			UI_CHK_CAMPARAM(tUI_CamStatus[tCamNum].tCamColorParam.ubColorBL, 		 64);
			UI_CHK_CAMPARAM(tUI_CamStatus[tCamNum].tCamColorParam.ubColorContrast,   64);
			UI_CHK_CAMPARAM(tUI_CamStatus[tCamNum].tCamColorParam.ubColorSaturation, 64);
			UI_CHK_CAMPARAM(tUI_CamStatus[tCamNum].tCamColorParam.ubColorHue, 		 64);
			UI_CHK_CAMSYS(tUI_CamStatus[tCamNum].tCamPsMode, POWER_NORMAL_MODE, POWER_NORMAL_MODE);
			UI_CHK_CAMSYS(tUI_CamStatus[tCamNum].tREC_Mode, REC_RECMODE_MAX, REC_MANUAL);
			UI_CHK_CAMSYS(tUI_CamStatus[tCamNum].tREC_Resolution, RECRES_MAX, RECRES_HD);
			UI_CHK_CAMSYS(tUI_CamStatus[tCamNum].tPHOTO_Func, PHOTOFUNC_MAX, PHOTOFUNC_OFF);
			UI_CHK_CAMSYS(tUI_CamStatus[tCamNum].tPHOTO_Resolution, PHOTORES_MAX, PHOTORES_3M);
			UI_CHK_CAMIMGSET(tUI_CamStatus[tCamNum].tCamImgFlip, CAMIMGFLIP_ENABLE, CAMIMGFLIP_DISABLE);
			UI_CHK_CAMIMGSET(tUI_CamStatus[tCamNum].tCamImgMirror, CAMIMGMIRROR_ENABLE, CAMIMGMIRROR_DISABLE);	
		}
		else
		{
			tUI_CamStatus[tCamNum].ulCAM_ID = INVALID_ID;
			UI_ResetDevSetting(tCamNum);
		}
	}
}
//------------------------------------------------------------------------------
void UI_UpdateDevStatusInfo(void)
{
	uint32_t ulUI_SFAddr = pSF_Info->ulSize - (UI_SF_START_SECTOR * pSF_Info->ulSecSize);
	UI_DeviceStatusInfo_t tUI_DevStsInfo = {{0}, {0}, {0}, {0}};

	memcpy(tUI_DevStsInfo.cbUI_DevStsTag, SF_AP_UI_SECTOR_TAG, sizeof(tUI_DevStsInfo.cbUI_DevStsTag) - 1);
	memcpy(tUI_DevStsInfo.cbUI_FwVersion, SN937XX_FW_VERSION, sizeof(tUI_DevStsInfo.cbUI_FwVersion) - 1);
	memcpy(tUI_DevStsInfo.tCAM_StatusInfo, tUI_CamStatus, (CAM_4T * sizeof(UI_CamStatus_t)));
	memcpy(&tUI_DevStsInfo.tCU_SettingInfo, &tUI_CuSetting, sizeof(UI_CUSetting_t));
	SF_DisableWrProtect();
	SF_Erase(SF_SE, ulUI_SFAddr, pSF_Info->ulSecSize, 1);
	SF_Write(ulUI_SFAddr, sizeof(UI_DeviceStatusInfo_t), (uint8_t *)&tUI_DevStsInfo);
	SF_EnableWrProtect();
}
//------------------------------------------------------------------------------
void UI_TimerEventStart(uint32_t ulTime_ms, void *pvRegCb)
{
	TIMER_SETUP_t tUI_TimerParam;

	tUI_TimerParam.tCLK 		= TIMER_CLK_EXTCLK;
	tUI_TimerParam.ulTmLoad 	= 10000 * ulTime_ms;
	tUI_TimerParam.ulTmCounter 	= tUI_TimerParam.ulTmLoad;
	tUI_TimerParam.ulTmMatch1 	= tUI_TimerParam.ulTmLoad + 1;
	tUI_TimerParam.ulTmMatch2 	= tUI_TimerParam.ulTmLoad + 1;
	tUI_TimerParam.tOF 			= TIMER_OF_ENABLE;
	tUI_TimerParam.tDIR 		= TIMER_DOWN_CNT;
	tUI_TimerParam.tEM 			= TIMER_CB;
	tUI_TimerParam.pvEvent 		= pvRegCb;
	TIMER_Start(TIMER2_1, tUI_TimerParam);
}
//------------------------------------------------------------------------------
void UI_TimerEventStop(void)
{
	TIMER_Stop(TIMER2_1);
}
//------------------------------------------------------------------------------
void UI_ScanModeTimerEvent(void)
{
	UI_Event_t tScanEvent;
	osMessageQId *pUI_ScanEventQH = NULL;

	UI_TimerEventStop();
	tScanEvent.tEventType = SCANMODE_EVENT;
	tScanEvent.pvEvent 	  = NULL;
	pUI_ScanEventQH 	  = pUI_GetEventQueueHandle();
    osMessagePut(*pUI_ScanEventQH, &tScanEvent, 0);
}
//------------------------------------------------------------------------------
void UI_SetupScanModeTimer(uint8_t ubTimerEn)
{
	ubUI_ScanStartFlag = ubTimerEn;
	if(TRUE == ubTimerEn)
		UI_TimerEventStart((tUI_CuSetting.AutoScan.ubScanDuty * 1000), UI_ScanModeTimerEvent);
	else
		UI_TimerEventStop();
}
//------------------------------------------------------------------------------
void UI_EnableScanMode(void)
{
//	if(PS_ADOONLY_MODE != tUI_CuSetting.tPsMode)
		UI_CheckCameraSource4SV();
	UI_SetupScanModeTimer(TRUE);
}
//------------------------------------------------------------------------------
void UI_DisableScanMode(void)
{
	if(FALSE == ubUI_ScanStartFlag)
		return;
	UI_SetupScanModeTimer(FALSE);
}
//------------------------------------------------------------------------------
void UI_ScanModeExec(void)
{
	UI_CamNum_t tSearchCam = tCamViewSel.tCamViewPool[0];
	uint8_t ubSearchCnt;

	tSearchCam = tCamViewSel.tCamViewPool[0];	//! (PS_ADOONLY_MODE == tUI_CuSetting.tPsMode)?tUI_CuSetting.tAdoSrcCamNum:tCamViewSel.tCamViewPool[0];
	for(ubSearchCnt = 0; ubSearchCnt < tUI_CuSetting.ubTotalCamNum; ubSearchCnt++)
	{
		tSearchCam = ((tSearchCam + 1) >= ((DISPLAY_2T1R == tUI_CuSetting.ubTotalCamNum)?CAM_2T:CAM_4T))?CAM1:((UI_CamNum_t)(tSearchCam + 1));
		if(NO_CAM == tUI_CuSetting.AutoScan.tAutoScanCamPool[tSearchCam])
			continue;
		if((CAMS_2T_BWMODE == tUI_CuSetting.tCamsBwMode) && (tSearchCam > CAM2))
			continue;
		if(((CAMS_1T30_BWMODE == tUI_CuSetting.tCamsBwMode) ||
			(CAMS_1T60_BWMODE == tUI_CuSetting.tCamsBwMode)) && (tSearchCam > CAM1))
			continue;
		if(tUI_CamStatus[tSearchCam].ulCAM_ID != INVALID_ID)
		{
			if(0)	//! (PS_ADOONLY_MODE == tUI_CuSetting.tPsMode)
			{
				UI_SwitchAudioSource(tSearchCam);
				break;
			}
			else if(tSearchCam != tCamViewSel.tCamViewPool[0])
			{
				tCamViewSel.tCamViewType	= SCAN_VIEW;
				tCamViewSel.tCamViewPool[0] = tSearchCam;
				UI_SwitchCameraSource();
				UI_ClearCamConnectStatusFlag();
				break;
			}
		}
	}
	UI_SetupScanModeTimer(TRUE);
}
//------------------------------------------------------------------------------
UI_Result_t UI_CheckCameraSource4SV(void)
{
	UI_CamNum_t tCamViewNum;

	for(tCamViewNum = CAM1; tCamViewNum < tUI_CuSetting.ubTotalCamNum; tCamViewNum++)
	{
		if(NO_CAM == tUI_CuSetting.AutoScan.tAutoScanCamPool[tCamViewNum])
			continue;
		if(tUI_CamStatus[tCamViewNum].ulCAM_ID != INVALID_ID)
		{
			tCamViewSel.tCamViewType	= SCAN_VIEW;
			tCamViewSel.tCamViewPool[0] = tCamViewNum;
			tUI_CuSetting.tAdoSrcCamNum = tCamViewNum;
			return rUI_SUCCESS;
		}
	}
	return rUI_FAIL;
}
//------------------------------------------------------------------------------
void UI_SwitchCameraSource(void)
{
	APP_EventMsg_t tUI_SwitchBuMsg = {0};
    ubUI_DispChangeFlag=1;
	tUI_SwitchBuMsg.ubAPP_Event 	 = APP_VIEWTYPECHG_EVENT;
	tUI_SwitchBuMsg.ubAPP_Message[0] = 3;		//! Message Length	
	tUI_SwitchBuMsg.ubAPP_Message[1] = tCamViewSel.tCamViewType;
	tUI_SwitchBuMsg.ubAPP_Message[2] = tCamViewSel.tCamViewPool[0];
	tUI_SwitchBuMsg.ubAPP_Message[3] = tCamViewSel.tCamViewPool[1];
	tUI_SwitchBuMsg.ubAPP_Message[4] = ((SINGLE_VIEW == tCamViewSel.tCamViewType) || (SCAN_VIEW == tCamViewSel.tCamViewType))?tUI_CamStatus[tCamViewSel.tCamViewPool[0]].tCamConnSts:0;
	UI_SendMessageToAPP(&tUI_SwitchBuMsg);
	if((tCamViewSel.tCamViewType == SINGLE_VIEW) || (tCamViewSel.tCamViewType == SCAN_VIEW))
		tUI_CuSetting.tAdoSrcCamNum = tCamViewSel.tCamViewPool[0];
}
//------------------------------------------------------------------------------
void UI_SwitchAudioSource(UI_CamNum_t tCamNum)
{
	APP_EventMsg_t tUI_SwitchAdoSrcMsg = {0};

	tUI_CuSetting.tAdoSrcCamNum			 = tCamNum;
	tUI_SwitchAdoSrcMsg.ubAPP_Event 	 = APP_ADOSRCSEL_EVENT;
	tUI_SwitchAdoSrcMsg.ubAPP_Message[0] = 1;		//! Message Length
	tUI_SwitchAdoSrcMsg.ubAPP_Message[1] = tUI_CuSetting.tAdoSrcCamNum;
	tUI_SwitchAdoSrcMsg.ubAPP_Message[2] = TRUE;	//! (PS_ADOONLY_MODE == tUI_CuSetting.tPsMode)?FALSE:TRUE;
	UI_SendMessageToAPP(&tUI_SwitchAdoSrcMsg);
}
//------------------------------------------------------------------------------
void UI_SwitchViewTypeByTrxBwMode(UI_CamsBwMode_t tBwMode)
{
	tUI_CuSetting.tCamsBwMode = tBwMode;
//	UI_UpdateDevStatusInfo();
	switch(tUI_CuSetting.tCamsBwMode)
	{
		case CAMS_1T30_BWMODE:
		case CAMS_1T60_BWMODE:
			tCamViewSel.tCamViewType = SINGLE_VIEW;
			tCamViewSel.tCamViewPool[0] = CAM1;			
			break;
		case CAMS_2T_BWMODE:
			tCamViewSel.tCamViewType = DUAL_VIEW;
			tCamViewSel.tCamViewPool[0] = CAM1;
			tCamViewSel.tCamViewPool[1] = CAM2;
			break;
		case CAMS_4T_BWMODE:
			tCamViewSel.tCamViewType = H_VIEW;
			break;
		default:
			return;
	}
	UI_SwitchCameraSource();
}
//------------------------------------------------------------------------------
void UI_EngModeKey(void)
{
}
//------------------------------------------------------------------------------
void UI_EngModeCtrl(UI_ArrowKey_t tArrowKey)
{
#ifdef A7130
	pvUiFuncPtr UI_EngFuncPrt[] = {[UP_ARROW] 	 = EN_UpKey,
								   [DOWN_ARROW]	 = EN_DownKey,
								   NULL, NULL,
								   [ENTER_ARROW] = EN_EnterKey,
								   NULL};
	switch(tArrowKey)
	{
		case EXIT_ARROW:
		{
			EN_OpenEnMode(FALSE);
			UI_ClearCamConnectStatusFlag();
			tUI_State = UI_DISPLAY_STATE;
			break;
		}
		default:
			if(UI_EngFuncPrt[tArrowKey])
				UI_EngFuncPrt[tArrowKey]();
			break;
	}
#endif
}
//------------------------------------------------------------------------------
void UI_DisplayAppPairingScreen(void)
{
	OSD_IMG_INFO tOsdImgInfo;

	ubUI_StopUpdateStsBarFlag = TRUE;
	UI_ClearOsdImage();
	OSD_Weight(OSD_WEIGHT_8DIV8);
	tOSD_GetOsdImgInfor(1, OSD_IMG1, OSD1IMG_APPPAIRBG_ICON, 1, &tOsdImgInfo);
	tOSD_Img1(&tOsdImgInfo, OSD_UPDATE);
	tUI_State = UI_PAIRING_STATE;
}
//------------------------------------------------------------------------------
void UI_PairingControl(UI_ArrowKey_t tArrowKey)
{
	APP_EventMsg_t tUI_PairMessage = {0};

	tUI_PairMessage.ubAPP_Event = APP_PAIRING_STOP_EVENT;
	UI_SendMessageToAPP(&tUI_PairMessage);
}
//------------------------------------------------------------------------------
void UI_FwUpgViaSdCard(void)
{
	OSD_IMG_INFO tOsdImgInfo[5];

	if(UI_DISPLAY_STATE != tUI_State)
		return;

	if(tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_FWUSDUPGDIAG_ICON, 5, &tOsdImgInfo[0]) != OSD_OK)
	{
		printd(DBG_ErrorLvl, "Load OSD Image FAIL, pls check (%d) !\n", __LINE__);
		return;
	}
	UI_ClearOsdImage();
	OSD_Weight(OSD_WEIGHT_8DIV8);
	tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
	tOSD_Img2(&tOsdImgInfo[1], OSD_QUEUE);
	tOSD_Img2(&tOsdImgInfo[4], OSD_UPDATE);
	tUI_State = UI_SDFWUPG_STATE;
}
//------------------------------------------------------------------------------
void UI_FwUpgExecSel(UI_ArrowKey_t tArrowKey)
{
	static uint8_t ubUI_FwuSelIdx = TRUE;
	uint8_t ubPrevFwuSelIdx = TRUE;
	uint16_t uwFwuSelImgIdx[2] = {OSD2IMG_FWUSDUPGNONOR_ICON, OSD2IMG_FWUSDUPGYESNOR_ICON};
	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(TRUE == ubUI_FwuSelIdx)
				return;
			ubPrevFwuSelIdx = ubUI_FwuSelIdx;
			ubUI_FwuSelIdx = TRUE;
			break;
		case RIGHT_ARROW:
			if(FALSE == ubUI_FwuSelIdx)
				return;
			ubPrevFwuSelIdx = ubUI_FwuSelIdx;
			ubUI_FwuSelIdx = FALSE;
			break;
		case ENTER_ARROW:
			if(TRUE == ubUI_FwuSelIdx)
			{
				UI_Event_t tSdFwUpgEvent;
				osMessageQId *pUI_EventQH = NULL;

				tSdFwUpgEvent.tEventType = FWUPG_EVENT;
				tSdFwUpgEvent.pvEvent  	 = NULL;
				pUI_EventQH 	  	 	 = pUI_GetEventQueueHandle();
				osMessagePut(*pUI_EventQH, &tSdFwUpgEvent, 0);
				ubUI_FwuSelIdx = TRUE;
				tUI_State = UI_DISPLAY_STATE;
				return;
			}
		case EXIT_ARROW:
		{
			tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
			UI_ClearStatusBarOsdIcon();
			UI_ClearCamConnectStatusFlag();
			OSD_Weight(OSD_WEIGHT_6DIV8);
			UI_ClearOsdImage();
			ubUI_FwuSelIdx = TRUE;
			tUI_State = UI_DISPLAY_STATE;
			return;
		}
		default:
			return;
	}
	UI_DrawHLandNormalIcon(uwFwuSelImgIdx[ubPrevFwuSelIdx], (uwFwuSelImgIdx[ubUI_FwuSelIdx]+UI_ICON_HIGHLIGHT));
}
//------------------------------------------------------------------------------
void UI_UpdateRecStsIcon(void)
{
	if((UI_SHOWSTSICON_STATE != tUI_State) ||
	   (!tUI_CuSetting.ubVdoRecStsCnt))
		return;
	if(!(--tUI_CuSetting.ubVdoRecStsCnt))
	{
		OSD_IMG_INFO tOsdImgInfo;

		//UI_ClearCamConnectStatusFlag();
		tOsdImgInfo.uwHSize  = 152;
		tOsdImgInfo.uwVSize  = 100;
		tOsdImgInfo.uwXStart = uwOSD_GetHSize() - tOsdImgInfo.uwHSize;
		tOsdImgInfo.uwYStart = 80;
		OSD_EraserImg2(&tOsdImgInfo);
		tUI_State = UI_DISPLAY_STATE;
	}
}
//------------------------------------------------------------------------------
void UI_UpdateWarningNoteIcon(void)
{
	if((UI_SHOWSTSICON_STATE != tUI_State) ||
	   (!tUI_CuSetting.WarnIcon.ubWarnUpdateCnt))
		return;
	if(!(--tUI_CuSetting.WarnIcon.ubWarnUpdateCnt))
	{
		OSD_IMG_INFO tOsdImgInfo;

		UI_ClearCamConnectStatusFlag();
		tOsdImgInfo.uwXStart = 315;
		tOsdImgInfo.uwYStart = 170;
		tOsdImgInfo.uwHSize  = 370;
		tOsdImgInfo.uwVSize  = 108;
		OSD_EraserImg2(&tOsdImgInfo);
		tUI_State = UI_DISPLAY_STATE;
	}
}
//------------------------------------------------------------------------------
void UI_SdCardFormatMenu(UI_ArrowKey_t tArrowKey)
{
	OSD_IMG_INFO tOsdImgInfo;
	uint16_t uwSdfSelImgIdx[2] = {OSD2IMG_SDFNONOR_ICON, OSD2IMG_SDFYESNOR_ICON};
	static uint8_t ubUI_SdfItmSel = FALSE;
	uint8_t ubPrevSdfSel;
	FS_FMT_STATUS tSDF_Ret = FORMAT_FAIL;

	switch(tArrowKey)
	{
		case LEFT_ARROW:
			if(TRUE == ubUI_SdfItmSel)
				return;
			ubPrevSdfSel = ubUI_SdfItmSel;
			ubUI_SdfItmSel = TRUE;
			break;
		case RIGHT_ARROW:
			if(FALSE == ubUI_SdfItmSel)
				return;
			ubPrevSdfSel = ubUI_SdfItmSel;
			ubUI_SdfItmSel = FALSE;
			break;
		case ENTER_ARROW:
			if(TRUE == ubUI_SdfItmSel)
            {
				OSD_IMG_INFO tSdfOsdImgInfo[3];
				UI_FuncExecMsg_t tWorkAct;
				uint8_t ubSdFmtRet;

				tWorkAct.uwFunc = UI_SDCARDFMT_ACT;
				osMessagePut(osUI_FuncsExecQue, &tWorkAct, 0);
				osMessageGet(osUI_FuncsFinExecQue, &ubSdFmtRet, osWaitForever);
				tSDF_Ret = (rUI_SUCCESS == ubSdFmtRet)?FORMAT_OK:FORMAT_FAIL;
				tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SDFINGRET_BG, 3, &tSdfOsdImgInfo);
				tOSD_Img2(&tSdfOsdImgInfo[0], OSD_QUEUE);
				tOSD_Img2(&tSdfOsdImgInfo[1+tSDF_Ret], OSD_UPDATE);
				osDelay(1000);
            }
		case EXIT_ARROW:
			UI_ClearCamConnectStatusFlag();
			OSD_Weight(OSD_WEIGHT_6DIV8);
			tOsdImgInfo.uwXStart = 356;
			tOsdImgInfo.uwYStart = 216;
			tOsdImgInfo.uwHSize  = 288;
			tOsdImgInfo.uwVSize  = 168;			
			OSD_EraserImg2(&tOsdImgInfo);
			if(UI_REC_START == tUI_RecPlayAct.tRecAct)
			{
				tUI_RecPlayAct.tRecAct = UI_REC_STOP;
				if((TRUE == ubUI_SdfItmSel) && (FORMAT_OK == tSDF_Ret))
					UI_VideoRecordingExec(UI_REC_START);
			}
			ubUI_SdfItmSel = FALSE;
			tUI_State = UI_DISPLAY_STATE;
			return;
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, uwSdfSelImgIdx[ubPrevSdfSel], 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart = (TRUE == ubPrevSdfSel)?398:516;
	tOsdImgInfo.uwYStart = 333;
	tOSD_Img2(&tOsdImgInfo, OSD_QUEUE);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (uwSdfSelImgIdx[ubUI_SdfItmSel]+UI_ICON_HIGHLIGHT), 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart = (TRUE == ubUI_SdfItmSel)?398:516;
	tOsdImgInfo.uwYStart = 333;
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
}
//------------------------------------------------------------------------------
void UI_SdCardFormatFunc(UI_ArrowKey_t tArrowKey)
{
	switch(tUI_SdCardSts)
	{
		case UI_SD_NRDY:
			UI_SdCardFormatMenu(tArrowKey);
			break;
		case UI_SD_CFM:
			UI_RecordSDFSubSubMenu(tArrowKey);
			break;
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_SdCardFsFmtErrMenu(void)
{
	OSD_IMG_INFO tOsdImgInfo[6];

	tUI_CuSetting.IconSts.ubDrawStsIconFlag = TRUE;
	UI_ClearStatusBarOsdIcon();
	tUI_State = UI_SDCARDFMT_STATE;
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SDFBG_ICON, 6, &tOsdImgInfo);
	tOsdImgInfo[0].uwXStart = 356;
	tOsdImgInfo[0].uwYStart = 216;
	tOSD_Img2(&tOsdImgInfo[0], OSD_QUEUE);
	tOsdImgInfo[2].uwXStart = 516;
	tOsdImgInfo[2].uwYStart = 333;
	tOSD_Img2(&tOsdImgInfo[2], OSD_QUEUE);
	tOsdImgInfo[3].uwXStart = 398;
	tOsdImgInfo[3].uwYStart = 333;
	OSD_Weight(OSD_WEIGHT_8DIV8);
	tOSD_Img2(&tOsdImgInfo[3], OSD_UPDATE);
	tUI_SdCardSts = UI_SD_NRDY;
}
//------------------------------------------------------------------------------
void UI_PhotoCaptureFinish(uint8_t ubPhotoCapRet)
{
	OSD_IMG_INFO tOsdImgInfo;
	KNL_Status_t tPhotoCapSts = (KNL_Status_t)ubPhotoCapRet;

	if(KNL_ErrorFsFmt == tPhotoCapSts)
	{
		UI_SdCardFsFmtErrMenu();
		return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, (OSD2IMG_PHOTOCAPOK_ICON + tPhotoCapSts), 1, &tOsdImgInfo);
	tOsdImgInfo.uwXStart = uwOSD_GetHSize() - tOsdImgInfo.uwHSize;
	tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
	tUI_CuSetting.ubVdoRecStsCnt = UI_PHOTOGRAPHSTS_PERIOD;
	tUI_State = UI_SHOWSTSICON_STATE;
}
//------------------------------------------------------------------------------
void UI_PhotoPlayFinish(uint8_t ubPhtoCapRet)
{
	if(!ubPhtoCapRet)
	{
		OSD_IMG_INFO tOsdImgInfo;

		UI_ClearOsdImage();
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PHOTOPLAY_ICON, 1, &tOsdImgInfo);
		tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
		tUI_State = UI_PHOTOPLAYLIST_STATE;
	}
	else
	{
		printd(DBG_ErrorLvl, "Play Err !\n");
		tUI_State = UI_RECFILES_SEL_STATE;
	}
}
//------------------------------------------------------------------------------
void UI_VideoRecordingStsRpt(uint8_t ubRecSts)
{
	switch((KNL_Status_t)ubRecSts)
	{
		case KNL_ErrorNoCard:
        case KNL_ErrorTimeout:
		case KNL_ErrorCardNRdy:
		{
            uint8_t ubRecRpt = ubRecSts;
			OSD_IMG_INFO tOsdImgInfo;

			if(UI_DISPLAY_STATE != tUI_State)
				break;
			if((UI_SUBSUBMENU_STATE == tUI_State) || (UI_SUBMENU_STATE == tUI_State))
			{
				UI_ClearOsdImage();
				osDelay(100);
			}
			tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_PHOTOCAPNOCARD_ICON, 1, &tOsdImgInfo);
			tOsdImgInfo.uwXStart = uwOSD_GetHSize() - tOsdImgInfo.uwHSize;
			tOSD_Img2(&tOsdImgInfo, OSD_UPDATE);
			tUI_CuSetting.ubVdoRecStsCnt = UI_RECGRAPHSTS_PERIOD;
			tUI_State = UI_SHOWSTSICON_STATE;
			if(UI_REC_START == tUI_RecPlayAct.tRecAct)
			{
                osMessagePut(osUI_RecRptQueue, &ubRecRpt, 0);
				UI_ClearRecordStatusOsdImg();
			}
			break;
		}
		case KNL_ErrorFsFmt:
			if((UI_SUBSUBMENU_STATE == tUI_State) || (UI_SUBMENU_STATE == tUI_State))
			{
				UI_ClearOsdImage();
				osDelay(100);
			}
			UI_SdCardFsFmtErrMenu();
			break;
        case KNL_VDOREC_STOP_TIMEOUT: 
        {
			uint8_t ubRecRpt = ubRecSts;
            tUI_RecPlayAct.tRecAct = UI_REC_STOP;
			osMessagePut(osUI_RecRptQueue, &ubRecRpt, 0);
            break;
		}
		case KNL_VDOREC_STOP:
		{
			uint8_t ubRecRpt = ubRecSts;
            tUI_RecPlayAct.tRecAct = UI_REC_STOP;
			osMessagePut(osUI_RecRptQueue, &ubRecRpt, 0);
			break;
		}
		case KNL_VDOREC_START:
		{
			uint16_t uwLdState = UI_LD_DEFU;
			tUI_RecPlayAct.tRecAct = UI_REC_START;
			if(UI_RECORDING_MODE != tUI_CuSetting.tVdoMode)
			{
				ubUI_VdoRecChkFlag = FALSE;
				UI_VideoRecordingExec(UI_REC_STOP);
				break;
			}
			osMessagePut(osUI_OsdLdDispQueue, &uwLdState, 0);
			break;
		}
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_VideoRecordingExec(UI_RecordingAct_t tRecAct)
{
	KNL_RecordAct_t tUI_RecAct = {KNL_RECORDFUNC_DISABLE, NULL,};
	KNL_Status_t tUI_RecSts;

	if((TRUE == ubUI_VdoRecChkFlag) &&
	   ((tUI_RecPlayAct.tRecAct == tRecAct) || (UI_PHOTOCAP_MODE == tUI_CuSetting.tVdoMode)))
		return;

	tUI_RecAct.tRecordFunc     = ((REC_LOOPING == tUI_CuSetting.RecInfo.tREC_Mode) && (UI_REC_START == tRecAct))?KNL_RECORDFUNC_LOOP:KNL_RECORDFUNC_MANU;
	tUI_RecAct.pRecordStsNtyCb = UI_VideoRecordingStsRpt;
    tUI_RecAct.ubRecOnceStopCBFlag = NULL;
	tUI_RecSts = tKNL_ExecRecordFunc(tUI_RecAct);
	if(KNL_ERR != tUI_RecSts)
	{
        tUI_RecPlayAct.tRecAct = tRecAct;
		if(UI_REC_STOP == tUI_RecPlayAct.tRecAct)
		{
			uint8_t ubRecRpt;
            osMessageReset(osUI_RecRptQueue);
			osMessageGet(osUI_RecRptQueue, &ubRecRpt, osWaitForever);
		}
	}
	ubUI_VdoRecChkFlag = TRUE;
}
//------------------------------------------------------------------------------
//! Performance Debug
void UI_OsdDisplayFrmErrItem(UI_DisplayLocation_t tDispLoc)
{
#define DBGDISP_ICON_OFFSET 20
	uint16_t uwLcd_HSize  = uwOSD_GetHSize();
	uint16_t uwLcd_VSize  = uwOSD_GetVSize();
	uint16_t uwXOffset[11] = {[DISP_UPPER_LEFT] = 0,               [DISP_UPPER_RIGHT] = (uwLcd_HSize/2),
	                          [DISP_LOWER_LEFT] = 0, 			   [DISP_LOWER_RIGHT] = (uwLcd_HSize/2),
							  [DISP_LEFT] 	    = 0,			   [DISP_RIGHT] 	  = (uwLcd_HSize/2),
							  [DISP_H_L] 	    = 0, 			   [DISP_H_R] 		  = UI_HVIEW_ICON_XOFFSET,
							  [DISP_H_CU] 	    = 262, 		       [DISP_H_CL] 		  = 262};
	uint16_t uwYOffset[11] = {[DISP_UPPER_LEFT] = 0,               [DISP_UPPER_RIGHT] = 0,
	                          [DISP_LOWER_LEFT] = (uwLcd_VSize/2), [DISP_LOWER_RIGHT] = (uwLcd_VSize/2),
							  [DISP_LEFT] 	    = 0, 		       [DISP_RIGHT] 	  = 0,
							  [DISP_H_L] 	    = 0,  			   [DISP_H_R] 		  = 0,
							  [DISP_H_CU] 	    = 0, 		       [DISP_H_CL] 		  = (uwLcd_VSize/2)};
	uint8_t ubDbgItem;

	for(ubDbgItem = 0; ubDbgItem < MAX_DBG_ITEM; ubDbgItem++)
	{
		tUI_PerDbgOsdImgInfo[11+ubDbgItem].uwXStart = uwXOffset[tDispLoc];
		tUI_PerDbgOsdImgInfo[11+ubDbgItem].uwYStart = 165 + (DBGDISP_ICON_OFFSET * ubDbgItem) + uwYOffset[tDispLoc];
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[11+ubDbgItem], OSD_QUEUE);
		tUI_PerDbgOsdImgInfo[11+ubDbgItem].uwXStart = 0;
		tUI_PerDbgOsdImgInfo[11+ubDbgItem].uwYStart = 0;
	}
}
//------------------------------------------------------------------------------
void UI_OsdDisplayFrameSeqFunc(uint8_t ubCamNum, uint16_t uwFrameSeq, uint16_t uwXPos, uint16_t uwYPos)
{
	static uint8_t ubFrameSeq[CAM4 + 1][4]={{0xFF, 0xFF, 0xFF, 0xFF},
											{0xFF, 0xFF, 0xFF, 0xFF},
											{0xFF, 0xFF, 0xFF, 0xFF},
											{0xFF, 0xFF, 0xFF, 0xFF}};
	uint8_t ubTen = 0, ubUnit = 0, ubHun = 0, ubThus = 0;
	uint16_t uwXStart = 0;

	if((UI_DISPLAY_STATE != tUI_State) && (UI_SPRF_SEL_STATE != tUI_State))
	{	
		memset(ubFrameSeq, 0xFF, sizeof(ubFrameSeq));
		return;
	}
	osMutexWait(osUI_PerDbgMutex, osWaitForever);
	ubThus =  uwFrameSeq / 1000;
	//ubHun  = (uwFrameSeq - (ubThus * 1000)) / 100;
	//ubTen  = (uwFrameSeq - ((ubThus * 1000) + (ubHun * 100))) / 10;
	//ubUnit = (uwFrameSeq - ((ubThus * 1000) + (ubHun * 100) + (ubTen * 10)));
	ubHun  = (uwFrameSeq % 1000) / 100;
	ubTen  = (uwFrameSeq % 100) / 10;
	ubUnit = uwFrameSeq % 10;
	tUI_PerDbgOsdImgInfo[ubThus].uwXStart  = uwXPos;
	if (ubThus != ubFrameSeq[ubCamNum][3])
	{
		tUI_PerDbgOsdImgInfo[ubThus].uwYStart  = 115 + uwYPos;
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubThus], OSD_QUEUE);
		ubFrameSeq[ubCamNum][3] = ubThus;
	}
	uwXStart = tUI_PerDbgOsdImgInfo[ubThus].uwXStart;
//	tUI_PerDbgOsdImgInfo[ubThus].uwXStart  = 0;
//	tUI_PerDbgOsdImgInfo[ubThus].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubThus].uwHSize;
	if (ubHun != ubFrameSeq[ubCamNum][2])
	{
		tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 115 + uwYPos;
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubHun], OSD_QUEUE);
		ubFrameSeq[ubCamNum][2] = ubHun;
	}
	uwXStart = tUI_PerDbgOsdImgInfo[ubHun].uwXStart;
//	tUI_PerDbgOsdImgInfo[ubHun].uwXStart   = 0;
//	tUI_PerDbgOsdImgInfo[ubHun].uwYStart   = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubHun].uwHSize;
	if (ubTen != ubFrameSeq[ubCamNum][1])
	{
		tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 115 + uwYPos;
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
		ubFrameSeq[ubCamNum][1] = ubTen;
	}
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
//	tUI_PerDbgOsdImgInfo[ubTen].uwXStart   = 0;
//	tUI_PerDbgOsdImgInfo[ubTen].uwYStart   = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart =  uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 115 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
//	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart  = 0;
//	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart  = 0;
	osMutexRelease(osUI_PerDbgMutex);
}
//------------------------------------------------------------------------------
void UI_OsdDisplayFpsFunc(uint8_t ubCamNum, uint16_t uwFps, uint16_t uwXPos, uint16_t uwYPos)
{
	static uint8_t ubFps[CAM4 + 1][2]={{0xFF, 0xFF},
									   {0xFF, 0xFF},
									   {0xFF, 0xFF},
									   {0xFF, 0xFF}};
	uint8_t ubTen = 0, ubUnit = 0;
	uint16_t uwXStart = 0;

	if((UI_DISPLAY_STATE != tUI_State) && (UI_SPRF_SEL_STATE != tUI_State))
	{
		memset(ubFps, 0xFF, sizeof(ubFps));
		return;
	}
	osMutexWait(osUI_PerDbgMutex, osWaitForever);
	tUI_PerDbgOsdImgInfo[10].uwXStart = 60 + uwXPos;
	if (0xFF == ubFps[ubCamNum][1])
	{
		tUI_PerDbgOsdImgInfo[10].uwYStart = 115 + uwYPos;
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[10], OSD_QUEUE);
	}
	uwXStart = tUI_PerDbgOsdImgInfo[10].uwXStart;
	//tUI_PerDbgOsdImgInfo[10].uwXStart  	  = 0;
	//tUI_PerDbgOsdImgInfo[10].uwYStart  	  = 0;
	ubTen  = uwFps / 10;
	ubUnit = uwFps % 10;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[10].uwHSize;
	if (ubTen != ubFps[ubCamNum][1])
	{
		tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 115 + uwYPos;
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	}
	if (ubUnit != ubFps[ubCamNum][0])
	{
		uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
		//tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
		//tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
		tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
		tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 115 + uwYPos;
		tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
		ubFps[ubCamNum][0] = ubUnit;
		ubFps[ubCamNum][1] = ubTen;
		//tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
		//tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	}
	else if (ubTen != ubFps[ubCamNum][1])
	{
		OSD_UpdateQueueBuf();
		ubFps[ubCamNum][1] = ubTen;
	}
	osMutexRelease(osUI_PerDbgMutex);
}
//------------------------------------------------------------------------------
void UI_OsdDisplayRfBwFunc(uint8_t ubCamNum, uint16_t uwBw, uint16_t uwXPos, uint16_t uwYPos)
{
	uint8_t ubHun = 0, ubTen = 0, ubUnit = 0;
	uint16_t uwXStart = 0;

	if(UI_DISPLAY_STATE != tUI_State)
		return;
	osMutexWait(osUI_PerDbgMutex, osWaitForever);
	tUI_PerDbgOsdImgInfo[10].uwXStart = uwXPos;
	tUI_PerDbgOsdImgInfo[10].uwYStart = 125 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[10], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[10].uwXStart;
	tUI_PerDbgOsdImgInfo[10].uwXStart  	  = 0;
	tUI_PerDbgOsdImgInfo[10].uwYStart  	  = 0;
	ubHun  = uwBw / 100;
	ubTen  = (uwBw -  (ubHun* 100)) / 10;
	ubUnit = (uwBw - ((ubHun * 100) + (ubTen * 10)));
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[10].uwHSize;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 125 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubHun], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubHun].uwXStart;
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubHun].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 125 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 125 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	osMutexRelease(osUI_PerDbgMutex);
}
//------------------------------------------------------------------------------
void UI_OsdDisplaySPRfStatus(uint8_t ubCamNum, uint16_t uwValue, uint16_t uwXPos, uint16_t uwYPos)
{
#ifdef S2019A
	OSD_IMG_INFO tUI_sPRfDbgOsdImgInfo;
	uint8_t ubHun = 0, ubTen = 0, ubUnit = 0;
	uint8_t ubCh = 0, ubRssi = 0, ubPer = 0, ubBufNum = 0;
	uint16_t uwXStart = 0;

	if((UI_DISPLAY_STATE != tUI_State) && (UI_SPRF_SEL_STATE != tUI_State))
		return;
	osMutexWait(osUI_PerDbgMutex, osWaitForever);
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SPRFCHDBGITEM_ICON, 1, &tUI_sPRfDbgOsdImgInfo);
	//! CH
	ubCh = ubsPRF_GetWorkCh();
	tUI_sPRfDbgOsdImgInfo.uwXStart = uwXPos;
	tUI_sPRfDbgOsdImgInfo.uwYStart = 140 + uwYPos;
	tOSD_Img2(&tUI_sPRfDbgOsdImgInfo, OSD_QUEUE);
	uwXStart = tUI_sPRfDbgOsdImgInfo.uwXStart;
	ubTen  = ubCh / 10;
	ubUnit = (ubCh - (ubTen * 10));
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[12].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubUnit].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart  = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	//! RSSI
	ubRssi = tsPRF_GetRssi();
	tUI_PerDbgOsdImgInfo[10].uwXStart = 110 + uwXPos;
	tUI_PerDbgOsdImgInfo[10].uwYStart = 115 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[10], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[10].uwXStart;
	tUI_PerDbgOsdImgInfo[10].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[10].uwYStart = 0;
	ubHun  = ubRssi / 100;
	ubTen  = (ubRssi -  (ubHun* 100)) / 10;
	ubUnit = (ubRssi - ((ubHun * 100) + (ubTen * 10)));
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[10].uwHSize;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 115 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubHun], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubHun].uwXStart;
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubHun].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 115 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 115 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	//! PER
	ubPer = tsPRF_GetPER((sPRF_DevId_t)(sPRF_STA1+ubCamNum));
	tUI_PerDbgOsdImgInfo[10].uwXStart = 60 + uwXPos;
	tUI_PerDbgOsdImgInfo[10].uwYStart = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[10], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[10].uwXStart;
	tUI_PerDbgOsdImgInfo[10].uwXStart  	  = 0;
	tUI_PerDbgOsdImgInfo[10].uwYStart  	  = 0;
	ubHun  = ubPer / 100;
	ubTen  = (ubPer -  (ubHun* 100)) / 10;
	ubUnit = (ubPer - ((ubHun * 100) + (ubTen * 10)));
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[10].uwHSize;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubHun], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubHun].uwXStart;
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubHun].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	//! TX Buffer
	ubBufNum = tsPRF_GetTxBufNum((sPRF_DevId_t)(sPRF_STA1+ubCamNum));
	tUI_PerDbgOsdImgInfo[10].uwXStart = 110 + uwXPos;
	tUI_PerDbgOsdImgInfo[10].uwYStart = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[10], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[10].uwXStart;
	tUI_PerDbgOsdImgInfo[10].uwXStart  	  = 0;
	tUI_PerDbgOsdImgInfo[10].uwYStart  	  = 0;
	ubTen  = ubBufNum / 10;
	ubUnit = ubBufNum - (ubTen * 10);
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[10].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart  = 140 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	//! RX Buffer
	ubBufNum = ubKNL_GetSPRFDataBufNum((sPRF_DevId_t)(sPRF_STA1+ubCamNum));
	tUI_PerDbgOsdImgInfo[10].uwXStart = 110 + uwXPos;
	tUI_PerDbgOsdImgInfo[10].uwYStart = 160 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[10], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[10].uwXStart;
	tUI_PerDbgOsdImgInfo[10].uwXStart  	  = 0;
	tUI_PerDbgOsdImgInfo[10].uwYStart  	  = 0;
	ubTen  = ubBufNum / 10;
	ubUnit = ubBufNum - (ubTen * 10);
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[10].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 160 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart  = 160 + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart = 0;
	osMutexRelease(osUI_PerDbgMutex);
#endif
}
//------------------------------------------------------------------------------
void UI_OsdDisplaySPRfLatencyRpt(uint8_t ubCamNum, uint16_t uwValue, uint16_t uwXPos, uint16_t uwYPos)
{
#ifdef S2019A
	uint8_t ubHun = 0, ubTen = 0, ubUnit = 0;
	uint8_t ubLatyType = 0;
	uint16_t uwXStart = 0;

	if((UI_DISPLAY_STATE != tUI_State) && (UI_SPRF_SEL_STATE != tUI_State))
		return;
	osMutexWait(osUI_PerDbgMutex, osWaitForever);
	ubLatyType = (ubCamNum >> 4) & 0xF;
	tUI_LatyDbgOsdImgInfo[9+ubLatyType].uwXStart = uwXPos;
	tUI_LatyDbgOsdImgInfo[9+ubLatyType].uwYStart = 90 + uwYPos;
	tOSD_Img2(&tUI_LatyDbgOsdImgInfo[9+ubLatyType], OSD_QUEUE);
	uwXStart = tUI_LatyDbgOsdImgInfo[9+ubLatyType].uwXStart;
	tUI_LatyDbgOsdImgInfo[9+ubLatyType].uwXStart = 0;
	tUI_LatyDbgOsdImgInfo[9+ubLatyType].uwYStart = 0;
	if(uwValue > 999)
		uwValue = 999;
	ubHun  = uwValue / 100;
	ubTen  = (uwValue -  (ubHun* 100)) / 10;
	ubUnit = (uwValue - ((ubHun * 100) + (ubTen * 10)));
	tUI_LatyDbgOsdImgInfo[ubHun].uwXStart  = uwXStart + tUI_LatyDbgOsdImgInfo[9+ubLatyType].uwHSize;
	tUI_LatyDbgOsdImgInfo[ubHun].uwYStart  = 90 + uwYPos;
	tOSD_Img2(&tUI_LatyDbgOsdImgInfo[ubHun], OSD_QUEUE);
	uwXStart = tUI_LatyDbgOsdImgInfo[ubHun].uwXStart;
	tUI_LatyDbgOsdImgInfo[ubHun].uwXStart  = 0;
	tUI_LatyDbgOsdImgInfo[ubHun].uwYStart  = 0;
	tUI_LatyDbgOsdImgInfo[ubTen].uwXStart  = uwXStart + tUI_LatyDbgOsdImgInfo[ubHun].uwHSize;
	tUI_LatyDbgOsdImgInfo[ubTen].uwYStart  = 90 + uwYPos;
	tOSD_Img2(&tUI_LatyDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_LatyDbgOsdImgInfo[ubTen].uwXStart;
	tUI_LatyDbgOsdImgInfo[ubTen].uwXStart  = 0;
	tUI_LatyDbgOsdImgInfo[ubTen].uwYStart  = 0;
	tUI_LatyDbgOsdImgInfo[ubUnit].uwXStart = uwXStart + tUI_LatyDbgOsdImgInfo[ubTen].uwHSize;
	tUI_LatyDbgOsdImgInfo[ubUnit].uwYStart = 90 + uwYPos;
	tOSD_Img2(&tUI_LatyDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_LatyDbgOsdImgInfo[ubUnit].uwXStart = 0;
	tUI_LatyDbgOsdImgInfo[ubUnit].uwYStart = 0;
	osMutexRelease(osUI_PerDbgMutex);
#endif
}
//------------------------------------------------------------------------------
void UI_OsdDisplayFrameErrType(uint8_t ubCamNum, uint16_t uwErrorType, uint16_t uwXPos, uint16_t uwYPos)
{
	uint8_t ubTen = 0, ubUnit = 0, ubHun = 0, ubThus = 0;
	uint16_t uwXStart = 0;

	if((UI_DISPLAY_STATE != tUI_State) && (UI_SPRF_SEL_STATE != tUI_State))
		return;
	osMutexWait(osUI_PerDbgMutex, osWaitForever);
	ubThus = ulUI_FrameErrCnt[ubCamNum][uwErrorType] / 1000;
	ubHun  = (ulUI_FrameErrCnt[ubCamNum][uwErrorType] - (ubThus * 1000)) / 100;
	ubTen  = (ulUI_FrameErrCnt[ubCamNum][uwErrorType] - ((ubThus * 1000) + (ubHun * 100))) / 10;
	ubUnit = (ulUI_FrameErrCnt[ubCamNum][uwErrorType] - ((ubThus * 1000) + (ubHun * 100) + (ubTen * 10)));
	tUI_PerDbgOsdImgInfo[ubThus].uwXStart  = 20 + uwXPos;
	tUI_PerDbgOsdImgInfo[ubThus].uwYStart  = 165 + (DBGDISP_ICON_OFFSET * uwErrorType) + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubThus], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubThus].uwXStart;
	tUI_PerDbgOsdImgInfo[ubThus].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubThus].uwYStart  = 0;
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart   = uwXStart + tUI_PerDbgOsdImgInfo[ubThus].uwHSize;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart   = 165 + (DBGDISP_ICON_OFFSET * uwErrorType) + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubHun], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubHun].uwXStart;
	tUI_PerDbgOsdImgInfo[ubHun].uwXStart   = 0;
	tUI_PerDbgOsdImgInfo[ubHun].uwYStart   = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart   = uwXStart + tUI_PerDbgOsdImgInfo[ubHun].uwHSize;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart   = 165 + (DBGDISP_ICON_OFFSET * uwErrorType) + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubTen], OSD_QUEUE);
	uwXStart = tUI_PerDbgOsdImgInfo[ubTen].uwXStart;
	tUI_PerDbgOsdImgInfo[ubTen].uwXStart   = 0;
	tUI_PerDbgOsdImgInfo[ubTen].uwYStart   = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart  = uwXStart + tUI_PerDbgOsdImgInfo[ubTen].uwHSize;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart  = 165 + (DBGDISP_ICON_OFFSET * uwErrorType) + uwYPos;
	tOSD_Img2(&tUI_PerDbgOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_PerDbgOsdImgInfo[ubUnit].uwXStart  = 0;
	tUI_PerDbgOsdImgInfo[ubUnit].uwYStart  = 0;
	osMutexRelease(osUI_PerDbgMutex);
}
//------------------------------------------------------------------------------
void UI_DisplayTrxInfo(UI_FuncExecMsg_t tPerRpt)
{
	static void (*pvUI_PerRptFunc[])(uint8_t, uint16_t, uint16_t, uint16_t) =
	{
		[PER_FRMSTS_RPT]     = UI_OsdDisplayFrameErrType,
		[PER_FRMSEQ_RPT]     = UI_OsdDisplayFrameSeqFunc,
		[PER_FPS_RPT] 	     = UI_OsdDisplayFpsFunc,
		[PER_RFBW_RPT] 	     = UI_OsdDisplayRfBwFunc,
		[PER_SPRFSTS_RPT] 	 = UI_OsdDisplaySPRfStatus,
		[PER_SPRFFRML_RPT]	  = UI_OsdDisplaySPRfLatencyRpt,
		[PER_SPRFMINL_RPT] 	  = UI_OsdDisplaySPRfLatencyRpt,
		[PER_SPRFAVGL_RPT] 	  = UI_OsdDisplaySPRfLatencyRpt,
	};
	uint16_t uwLcd_HSize  = uwOSD_GetHSize();
	uint16_t uwLcd_VSize  = uwOSD_GetVSize();
	uint16_t uwXOffset[11] = {[DISP_UPPER_LEFT] = 0,               [DISP_UPPER_RIGHT] = (uwLcd_HSize/2),
	                          [DISP_LOWER_LEFT] = 0, 			   [DISP_LOWER_RIGHT] = (uwLcd_HSize/2),
							  [DISP_LEFT] 	    = 0,			   [DISP_RIGHT] 	  = (uwLcd_HSize/2),
							  [DISP_H_L] 	    = 0, 			   [DISP_H_R] 		  = UI_HVIEW_ICON_XOFFSET,
							  [DISP_H_CU] 	    = 262, 		       [DISP_H_CL] 		  = 262};
	uint16_t uwYOffset[11] = {[DISP_UPPER_LEFT] = 0,               [DISP_UPPER_RIGHT] = 0,
	                          [DISP_LOWER_LEFT] = (uwLcd_VSize/2), [DISP_LOWER_RIGHT] = (uwLcd_VSize/2),
							  [DISP_LEFT] 	    = 0, 		       [DISP_RIGHT] 	  = 0,
							  [DISP_H_L] 	    = 0,  			   [DISP_H_R] 		  = 0,
							  [DISP_H_CU] 	    = 0, 		       [DISP_H_CL] 		  = (uwLcd_VSize/2)};
	UI_DisplayLocation_t tUI_DispLoc, t4TQuadDefuLoc[CAM_4T] = {DISP_UPPER_LEFT, DISP_UPPER_RIGHT, DISP_LOWER_LEFT, DISP_LOWER_RIGHT};
	uint8_t ubLatyType = 0, ubLatOffset = 0;

	if((SINGLE_VIEW == tCamViewSel.tCamViewType) && (((UI_CamNum_t)tPerRpt.ubCamNum != tCamViewSel.tCamViewPool[0])))
		return;
	if((VDO_DISP_TYPE == KNL_DISP_H) && (QUAD_VIEW == tCamViewSel.tCamViewType))
		tUI_DispLoc = t4TQuadDefuLoc[tPerRpt.ubCamNum];
	else
		tUI_DispLoc = (tCamViewSel.tCamViewType == SINGLE_VIEW)?DISP_UPPER_LEFT:
					  ((DISPLAY_4T1R == DISPLAY_MODE) && (tCamViewSel.tCamViewType == DUAL_VIEW))?((tPerRpt.ubCamNum == tCamViewSel.tCamViewPool[0])?DISP_LEFT:DISP_RIGHT):tUI_CamStatus[tPerRpt.ubCamNum].tCamDispLocation;
	ubLatyType  = (PER_SPRFMINL_RPT == tPerRpt.ubType)?1:(PER_SPRFAVGL_RPT == tPerRpt.ubType)?2:(PER_SPRFFRML_RPT == tPerRpt.ubType)?3:0;
	ubLatOffset = (PER_SPRFMINL_RPT == tPerRpt.ubType)?60:(PER_SPRFFRML_RPT == tPerRpt.ubType)?120:0;
	if(pvUI_PerRptFunc[tPerRpt.ubType])
		pvUI_PerRptFunc[tPerRpt.ubType](((ubLatyType << 4) | tPerRpt.ubCamNum), tPerRpt.uwFuncMsg, (uwXOffset[tUI_DispLoc]+ubLatOffset), uwYOffset[tUI_DispLoc]);
}
//------------------------------------------------------------------------------
void UI_PerReportFunc(uint8_t ubRptType, uint8_t ubCamNum, uint16_t uwValue)
{
	UI_FuncExecMsg_t tWorkAct;

	if(INVALID_ID == tUI_CamStatus[ubCamNum].ulCAM_ID)
		return;
	switch(ubRptType)
	{
		case PER_FRMSTS_RPT:
		case PER_FRMSEQ_RPT:
		case PER_FPS_RPT:
		case PER_RFBW_RPT:
		case PER_SPRFSTS_RPT:
		case PER_SPRFFRML_RPT:
		case PER_SPRFMINL_RPT:
		case PER_SPRFAVGL_RPT:
			if(PER_FRMSTS_RPT == ubRptType)
			{
				osMutexWait(osUI_PerDbgMutex, osWaitForever);
				++ulUI_FrameErrCnt[ubCamNum][uwValue];
				osMutexRelease(osUI_PerDbgMutex);
			}
			if((SINGLE_VIEW == tCamViewSel.tCamViewType) && (((UI_CamNum_t)ubCamNum != tCamViewSel.tCamViewPool[0])))
				return;
			tWorkAct.uwFunc 	= UI_PERDBGRPT_ACT;
			tWorkAct.ubCamNum 	= ubCamNum;
			tWorkAct.ubType 	= ubRptType;
			tWorkAct.uwFuncMsg  = uwValue;
			osMessagePut(osUI_FuncsExecQue, &tWorkAct, 0);
		default:
			break;
	}
}
//------------------------------------------------------------------------------
void UI_EnPerDebugMode(void)
{
	static uint8_t ubUI_LdPerDbgOsdImgFlag = FALSE;
	UI_CamNum_t tCamNum;
	UI_CUReqCmd_t tPerDbgCmd;
	UI_Result_t tPerDbgNotifyRet = rUI_SUCCESS;
	uint8_t ubCnt;

	if((APP_LOSTLINK_STATE == tUI_SyncAppState) ||
	   (UI_DISPLAY_STATE != tUI_State))
		return;
	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		for(ubCnt = 0; ubCnt < MAX_DBG_ITEM; ubCnt++)
			ulUI_FrameErrCnt[tCamNum][ubCnt] = 0;
	}
	if(FALSE == ubUI_LdPerDbgOsdImgFlag)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SYSNUM0_ICON, 11, &tUI_PerDbgOsdImgInfo[0]);
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_TRXERR1TYPE,   6, &tUI_PerDbgOsdImgInfo[11]);
		ubUI_LdPerDbgOsdImgFlag = TRUE;
	}
	ubUI_PerDebugEn	= !ubUI_PerDebugEn;
	KNL_EnPerDebugMode(((ubUI_PerDebugEn)?KNL_PERDBG_ON:KNL_PERDBG_OFF), UI_PerReportFunc);
	if(FALSE == ubUI_PerDebugEn)
	{
		UI_ClearOsdImage();
		tUI_CuSetting.IconSts.ubDrawStsIconFlag = FALSE;
		UI_ClearCamConnectStatusFlag();
	}
	for(tCamNum = CAM1; tCamNum < tUI_CuSetting.ubTotalCamNum; tCamNum++)
	{
		if((INVALID_ID == tUI_CamStatus[tCamNum].ulCAM_ID) ||
		   (CAM_OFFLINE == tUI_CamStatus[tCamNum].tCamConnSts))
			continue;
		tPerDbgCmd.tDS_CamNum 				= tCamNum;
		tPerDbgCmd.ubCmd[UI_TWC_TYPE]		= UI_SETTING;
		tPerDbgCmd.ubCmd[UI_SETTING_ITEM]   = UI_PERDBGMODE_SETTING;
		tPerDbgCmd.ubCmd[UI_SETTING_DATA]   = ubUI_PerDebugEn;
		tPerDbgCmd.ubCmd_Len  				= 3;
		tPerDbgNotifyRet = UI_SendRequestToCAM(osThreadGetId(), &tPerDbgCmd);
		if(rUI_SUCCESS != tPerDbgNotifyRet)
			printd(DBG_ErrorLvl, "CAM%d:Per Debug Notify Fail !\n", (tCamNum + 1));
	}
}
#ifdef S2019A
//------------------------------------------------------------------------------
void UI_EnLatencyRpt(void)
{
	static uint8_t ubUI_LdLatyDbgOsdImgFlag = FALSE;

	if((APP_LOSTLINK_STATE == tUI_SyncAppState) ||
	   (UI_SPRF_SEL_STATE != tUI_State))
		return;
	ubUI_LatenyRptEn = !ubUI_LatenyRptEn;
	KNL_EnPerDebugMode(((ubUI_LatenyRptEn)?KNL_LATYDBG_ON:KNL_LATYDBG_OFF), UI_PerReportFunc);
	if(FALSE == ubUI_LatenyRptEn)
	{
		OSD_IMG_INFO tOsdImgInfo;
		tOsdImgInfo.uwXStart = 0;
		tOsdImgInfo.uwYStart = 90;
		tOsdImgInfo.uwHSize  = 200;
		tOsdImgInfo.uwVSize  = 20;
		OSD_EraserImg2(&tOsdImgInfo);
	}
	else if(FALSE == ubUI_LdLatyDbgOsdImgFlag)
	{
		tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SYS1NUM0_ICON, 13, &tUI_LatyDbgOsdImgInfo[0]);
		ubUI_LdLatyDbgOsdImgFlag = TRUE;
	}
	sPRF_EnLowLatencyMode(ubUI_LatenyRptEn);
}
//------------------------------------------------------------------------------
void UI_SetSPRfWorkCh(void)
{
	OSD_IMG_INFO tChOsdImgInfo[11];
	uint8_t ubTen = 0, ubUnit = 0;

	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SYSNUM0_ICON, 11, &tChOsdImgInfo[0]);
	tChOsdImgInfo[10].uwXStart = 0;
	tChOsdImgInfo[10].uwYStart = 360;
	tOSD_Img2(&tChOsdImgInfo[10], OSD_QUEUE);
	ubTen  = ubUI_sPRfChSel / 10;
	ubUnit = ubUI_sPRfChSel - (ubTen * 10);
	tChOsdImgInfo[ubTen].uwXStart = 10;
	tChOsdImgInfo[ubTen].uwYStart = 360;
	tOSD_Img2(&tChOsdImgInfo[ubTen], OSD_QUEUE);
	tChOsdImgInfo[ubUnit].uwXStart = 20;
	tChOsdImgInfo[ubUnit].uwYStart = 360;
	tOSD_Img2(&tChOsdImgInfo[ubUnit], OSD_UPDATE);
	tUI_State = UI_SPRF_SEL_STATE;
}
#endif		//! End of #ifdef S2019A
//------------------------------------------------------------------------------
void UI_sPRfChSelection(UI_ArrowKey_t tArrowKey)
{
#ifdef S2019A
	static uint8_t ubUI_RecordsPRfCh = 0;
	OSD_IMG_INFO tChOsdImgInfo[11];
	uint8_t ubTen = 0, ubUnit = 0;

	switch(tArrowKey)
	{
		case UP_ARROW:
			if((ubUI_sPRfChSel + 1) > 14)
				ubUI_sPRfChSel = 0;		//! return;
			ubUI_RecordsPRfCh = ubUI_sPRfChSel;
			ubUI_sPRfChSel++;
			break;
		case DOWN_ARROW:
			if(!ubUI_sPRfChSel)
				ubUI_sPRfChSel = 15;	//! return;
			ubUI_RecordsPRfCh = ubUI_sPRfChSel;
			ubUI_sPRfChSel--;
			break;
		case RIGHT_ARROW:
			UI_ClearCamConnectStatusFlag();
			tChOsdImgInfo[10].uwHSize  = 100;
			tChOsdImgInfo[10].uwVSize  = 40;
			tChOsdImgInfo[10].uwXStart = 0;
			tChOsdImgInfo[10].uwYStart = 360;
			OSD_EraserImg2(&tChOsdImgInfo[10]);
			UI_EnLatencyRpt();
			tUI_State = UI_DISPLAY_STATE;
			return;
		case ENTER_ARROW:
			if((ubUI_RecordsPRfCh == ubUI_sPRfChSel) && (ubUI_sPRfChSel))
				return;
			osMutexWait(osUI_PerDbgMutex, osWaitForever);
			if(!ubUI_sPRfChSel)
			{
				sPRF_EnAutoSwCh(TRUE);
				sPRF_SetWorkCh(1);
			}
			else
			{
				sPRF_EnAutoSwCh(FALSE);
				sPRF_SetWorkCh(ubUI_sPRfChSel);
			}
			UI_ClearCamConnectStatusFlag();
			tChOsdImgInfo[10].uwHSize  = 100;
			tChOsdImgInfo[10].uwVSize  = 40;
			tChOsdImgInfo[10].uwXStart = 0;
			tChOsdImgInfo[10].uwYStart = 310;
			OSD_EraserImg2(&tChOsdImgInfo[10]);
			tUI_State = UI_DISPLAY_STATE;
			osMutexRelease(osUI_PerDbgMutex);
			return;
		default:
			return;
	}
	tOSD_GetOsdImgInfor(1, OSD_IMG2, OSD2IMG_SYSNUM0_ICON, 10, &tChOsdImgInfo[0]);
	ubTen  = ubUI_sPRfChSel / 10;
	ubUnit = ubUI_sPRfChSel - (ubTen * 10);
	tChOsdImgInfo[ubTen].uwXStart = 10;
	tChOsdImgInfo[ubTen].uwYStart = 360;
	tOSD_Img2(&tChOsdImgInfo[ubTen], OSD_QUEUE);
	tChOsdImgInfo[ubUnit].uwXStart = 20;
	tChOsdImgInfo[ubUnit].uwYStart = 360;
	tOSD_Img2(&tChOsdImgInfo[ubUnit], OSD_UPDATE);
#endif
}
#endif		//! End of #ifdef BSP_D_SNCC71_GM8285C_RX_V2
