//====== Copyright © Sandern Corporation, All rights reserved. ===========//
//
// Purpose: Interface of wars_steamugc.dll.
//
// wars_steamugc.dll holds the only code that is built against the Steamworks
// SDK 1.65 headers (src/wars_steamugc), which may not be committed. Building
// client.dll and server.dll doesn't need those headers: they load the dll
// at runtime (wars_workshop_steam.cpp) and the Workshop is not available when
// it is missing. The dll is built with "compile_lw_engine.bat --workshop" and
// shipped in lambdawars/bin next to client.dll.
//
// Only plain types cross this interface. Every caller (client.dll and
// server.dll, both loaded in one process on a listen server) creates its own
// instance with its own Steam interfaces.
//
// Change the interface only together with WARS_STEAMUGC_INTERFACE_VERSION, and
// rebuild and ship the dll with it: an older dll then refuses the new version
// and the Workshop is reported as not available instead of crashing.
//
//=============================================================================//

#ifndef WARS_STEAMUGC_INTERFACE_H
#define WARS_STEAMUGC_INTERFACE_H

#ifdef _WIN32
#pragma once
#endif

#include "wars_workshop_steam.h"

#define WARS_STEAMUGC_DLL_NAME				"wars_steamugc.dll"
#define WARS_STEAMUGC_CREATE_FUNCTION		"WarsSteamUGC_Create"
#define WARS_STEAMUGC_INTERFACE_VERSION		"WarsSteamUGC001"

// See wars_workshop_steam.h for what each function does
class IWarsSteamUGC
{
public:
	virtual void Release() = 0;

	virtual const char *GetUGCInterfaceVersion() = 0;
	virtual const char *GetUtilsInterfaceVersion() = 0;
	virtual bool Init( void *pSteamUGC, void *pSteamUtils ) = 0;
	virtual void Shutdown() = 0;
	virtual unsigned int GetAppID() = 0;
	virtual bool InitWorkshopForGameServer( unsigned int workshopDepotID, const char *pszFolder ) = 0;
	virtual bool IsAvailable() = 0;
	virtual const char *GetError() = 0;

	virtual int GetNumSubscribedItems() = 0;
	virtual int GetSubscribedItems( WorkshopItemId_t *pItems, int maxItems ) = 0;
	virtual unsigned int GetItemState( WorkshopItemId_t item ) = 0;
	virtual bool GetItemInstallInfo( WorkshopItemId_t item, char *pszFolder, int folderSize, unsigned long long *pSizeOnDisk, unsigned int *pTimeStamp ) = 0;
	virtual bool GetItemDownloadInfo( WorkshopItemId_t item, unsigned long long *pBytesDownloaded, unsigned long long *pBytesTotal ) = 0;
	virtual bool DownloadItem( WorkshopItemId_t item, bool bHighPriority ) = 0;
	virtual bool SubscribeItem( WorkshopItemId_t item ) = 0;
	virtual bool UnsubscribeItem( WorkshopItemId_t item ) = 0;

	virtual WorkshopAPICall_t CreateItem() = 0;
	virtual bool GetCreateItemResult( WorkshopAPICall_t call, WorkshopCallResult_t &result ) = 0;
	virtual WorkshopUpdateHandle_t StartItemUpdate( WorkshopItemId_t item ) = 0;
	virtual bool SetItemTitle( WorkshopUpdateHandle_t handle, const char *pszTitle ) = 0;
	virtual bool SetItemDescription( WorkshopUpdateHandle_t handle, const char *pszDescription ) = 0;
	virtual bool SetItemVisibility( WorkshopUpdateHandle_t handle, int visibility ) = 0;
	virtual bool SetItemTags( WorkshopUpdateHandle_t handle, const char **ppTags, int numTags ) = 0;
	virtual bool SetItemContent( WorkshopUpdateHandle_t handle, const char *pszFolder ) = 0;
	virtual bool SetItemPreview( WorkshopUpdateHandle_t handle, const char *pszPreviewFile ) = 0;
	virtual WorkshopAPICall_t SubmitItemUpdate( WorkshopUpdateHandle_t handle, const char *pszChangeNote ) = 0;
	virtual int GetItemUpdateProgress( WorkshopUpdateHandle_t handle, unsigned long long *pBytesProcessed, unsigned long long *pBytesTotal ) = 0;
	virtual bool GetSubmitItemUpdateResult( WorkshopAPICall_t call, WorkshopCallResult_t &result ) = 0;

	virtual WorkshopQueryHandle_t CreateQueryAll( int queryType, unsigned int page ) = 0;
	virtual WorkshopQueryHandle_t CreateQueryUser( unsigned int accountID, int list, int sortOrder, unsigned int page ) = 0;
	virtual WorkshopQueryHandle_t CreateQueryDetails( WorkshopItemId_t item ) = 0;
	virtual bool SetQuerySearchText( WorkshopQueryHandle_t handle, const char *pszText ) = 0;
	virtual bool AddQueryRequiredTag( WorkshopQueryHandle_t handle, const char *pszTag ) = 0;
	virtual bool SetQueryRankedByTrendDays( WorkshopQueryHandle_t handle, unsigned int days ) = 0;
	virtual WorkshopAPICall_t SendQuery( WorkshopQueryHandle_t handle ) = 0;
	virtual bool GetQueryCompleted( WorkshopAPICall_t call, WorkshopQueryResult_t &result ) = 0;
	virtual bool GetQueryItem( WorkshopQueryHandle_t handle, unsigned int index, WorkshopItemDetails_t &details ) = 0;
	virtual void ReleaseQuery( WorkshopQueryHandle_t handle ) = 0;
};

// Exported by wars_steamugc.dll as WARS_STEAMUGC_CREATE_FUNCTION. Returns a new
// instance, or NULL if the dll doesn't implement the requested version.
typedef IWarsSteamUGC *(*WarsSteamUGCCreateFn)( const char *pszVersion );

#endif // WARS_STEAMUGC_INTERFACE_H
