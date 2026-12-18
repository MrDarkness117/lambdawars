//====== Copyright © Sandern Corporation, All rights reserved. ===========//
//
// Purpose: Loads wars_steamugc.dll and forwards the WarsWorkshopSteam_ functions
//			to it. See wars_steamugc_interface.h.
//
// Built into client.dll and server.dll, each with its own instance of the
// dll's interface. When the dll is missing or a different version, every
// function returns "not available" and WarsWorkshopSteam_GetError says why.
// This file doesn't need the Steamworks SDK headers. It doesn't include
// cbase.h either; no precompiled header is used for it.
//
//=============================================================================//

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdio.h>

#include "wars_steamugc_interface.h"

static IWarsSteamUGC *s_pSteamUGC = NULL;
static bool s_bLoadAttempted = false;
static char s_szLoadError[512] = WARS_STEAMUGC_DLL_NAME " is not loaded";

// EResult k_EResultIOFailure
#define WORKSHOP_RESULT_IO_FAILURE 37

static void SetLoadError( const char *pszFormat, const char *pszArg )
{
	_snprintf_s( s_szLoadError, sizeof( s_szLoadError ), _TRUNCATE, pszFormat, pszArg );
}

//-----------------------------------------------------------------------------
// Purpose: Loads wars_steamugc.dll from the folder of this dll (lambdawars/bin).
//			Tried once: a missing dll doesn't appear while the game runs.
//-----------------------------------------------------------------------------
bool WarsWorkshopSteam_Load()
{
	if( s_pSteamUGC )
		return true;
	if( s_bLoadAttempted )
		return false;
	s_bLoadAttempted = true;

	char szPath[MAX_PATH];
	HMODULE hSelf = NULL;
	if( !GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			(LPCSTR)&WarsWorkshopSteam_Load, &hSelf ) )
	{
		SetLoadError( "Could not find the folder of this dll to load %s", WARS_STEAMUGC_DLL_NAME );
		return false;
	}
	DWORD len = GetModuleFileNameA( hSelf, szPath, sizeof( szPath ) );
	char *pSlash = ( len > 0 && len < sizeof( szPath ) ) ? strrchr( szPath, '\\' ) : NULL;
	if( !pSlash || (size_t)( pSlash + 1 - szPath ) + sizeof( WARS_STEAMUGC_DLL_NAME ) > sizeof( szPath ) )
	{
		SetLoadError( "Could not find the folder of this dll to load %s", WARS_STEAMUGC_DLL_NAME );
		return false;
	}
	strcpy_s( pSlash + 1, sizeof( szPath ) - ( pSlash + 1 - szPath ), WARS_STEAMUGC_DLL_NAME );

	// Stays loaded until the game quits
	HMODULE hModule = LoadLibraryA( szPath );
	if( !hModule )
	{
		SetLoadError( "%s is missing, so the Workshop is not available (build it with compile_lw_engine.bat --workshop)", szPath );
		return false;
	}

	WarsSteamUGCCreateFn pfnCreate = (WarsSteamUGCCreateFn)GetProcAddress( hModule, WARS_STEAMUGC_CREATE_FUNCTION );
	s_pSteamUGC = pfnCreate ? pfnCreate( WARS_STEAMUGC_INTERFACE_VERSION ) : NULL;
	if( !s_pSteamUGC )
	{
		SetLoadError( "%s is a different version than this dll needs (" WARS_STEAMUGC_INTERFACE_VERSION "). Rebuild it with compile_lw_engine.bat --workshop", szPath );
		FreeLibrary( hModule );
		return false;
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *WarsWorkshopSteam_GetUGCInterfaceVersion()
{
	return s_pSteamUGC ? s_pSteamUGC->GetUGCInterfaceVersion() : "";
}

const char *WarsWorkshopSteam_GetUtilsInterfaceVersion()
{
	return s_pSteamUGC ? s_pSteamUGC->GetUtilsInterfaceVersion() : "";
}

bool WarsWorkshopSteam_Init( void *pSteamUGC, void *pSteamUtils )
{
	return s_pSteamUGC && s_pSteamUGC->Init( pSteamUGC, pSteamUtils );
}

void WarsWorkshopSteam_Shutdown()
{
	if( s_pSteamUGC )
		s_pSteamUGC->Shutdown();
}

unsigned int WarsWorkshopSteam_GetAppID()
{
	return s_pSteamUGC ? s_pSteamUGC->GetAppID() : 0;
}

bool WarsWorkshopSteam_InitWorkshopForGameServer( unsigned int workshopDepotID, const char *pszFolder )
{
	return s_pSteamUGC && s_pSteamUGC->InitWorkshopForGameServer( workshopDepotID, pszFolder );
}

bool WarsWorkshopSteam_IsAvailable()
{
	return s_pSteamUGC && s_pSteamUGC->IsAvailable();
}

const char *WarsWorkshopSteam_GetError()
{
	return s_pSteamUGC ? s_pSteamUGC->GetError() : s_szLoadError;
}

//-----------------------------------------------------------------------------
// Purpose: Items
//-----------------------------------------------------------------------------
int WarsWorkshopSteam_GetNumSubscribedItems()
{
	return s_pSteamUGC ? s_pSteamUGC->GetNumSubscribedItems() : 0;
}

int WarsWorkshopSteam_GetSubscribedItems( WorkshopItemId_t *pItems, int maxItems )
{
	return s_pSteamUGC ? s_pSteamUGC->GetSubscribedItems( pItems, maxItems ) : 0;
}

unsigned int WarsWorkshopSteam_GetItemState( WorkshopItemId_t item )
{
	return s_pSteamUGC ? s_pSteamUGC->GetItemState( item ) : WORKSHOP_ITEM_NONE;
}

bool WarsWorkshopSteam_GetItemInstallInfo( WorkshopItemId_t item, char *pszFolder, int folderSize, unsigned long long *pSizeOnDisk, unsigned int *pTimeStamp )
{
	return s_pSteamUGC && s_pSteamUGC->GetItemInstallInfo( item, pszFolder, folderSize, pSizeOnDisk, pTimeStamp );
}

bool WarsWorkshopSteam_GetItemDownloadInfo( WorkshopItemId_t item, unsigned long long *pBytesDownloaded, unsigned long long *pBytesTotal )
{
	return s_pSteamUGC && s_pSteamUGC->GetItemDownloadInfo( item, pBytesDownloaded, pBytesTotal );
}

bool WarsWorkshopSteam_DownloadItem( WorkshopItemId_t item, bool bHighPriority )
{
	return s_pSteamUGC && s_pSteamUGC->DownloadItem( item, bHighPriority );
}

bool WarsWorkshopSteam_SubscribeItem( WorkshopItemId_t item )
{
	return s_pSteamUGC && s_pSteamUGC->SubscribeItem( item );
}

bool WarsWorkshopSteam_UnsubscribeItem( WorkshopItemId_t item )
{
	return s_pSteamUGC && s_pSteamUGC->UnsubscribeItem( item );
}

//-----------------------------------------------------------------------------
// Purpose: Publishing
//-----------------------------------------------------------------------------
static void SetCallFailed( WorkshopCallResult_t &result )
{
	result.bIOFailure = true;
	result.result = WORKSHOP_RESULT_IO_FAILURE;
	result.item = 0;
	result.bNeedsLegalAgreement = false;
}

WorkshopAPICall_t WarsWorkshopSteam_CreateItem()
{
	return s_pSteamUGC ? s_pSteamUGC->CreateItem() : WORKSHOP_API_CALL_INVALID;
}

bool WarsWorkshopSteam_GetCreateItemResult( WorkshopAPICall_t call, WorkshopCallResult_t &result )
{
	if( !s_pSteamUGC )
	{
		SetCallFailed( result );
		return true;
	}
	return s_pSteamUGC->GetCreateItemResult( call, result );
}

WorkshopUpdateHandle_t WarsWorkshopSteam_StartItemUpdate( WorkshopItemId_t item )
{
	return s_pSteamUGC ? s_pSteamUGC->StartItemUpdate( item ) : WORKSHOP_UPDATE_HANDLE_INVALID;
}

bool WarsWorkshopSteam_SetItemTitle( WorkshopUpdateHandle_t handle, const char *pszTitle )
{
	return s_pSteamUGC && s_pSteamUGC->SetItemTitle( handle, pszTitle );
}

bool WarsWorkshopSteam_SetItemDescription( WorkshopUpdateHandle_t handle, const char *pszDescription )
{
	return s_pSteamUGC && s_pSteamUGC->SetItemDescription( handle, pszDescription );
}

bool WarsWorkshopSteam_SetItemVisibility( WorkshopUpdateHandle_t handle, int visibility )
{
	return s_pSteamUGC && s_pSteamUGC->SetItemVisibility( handle, visibility );
}

bool WarsWorkshopSteam_SetItemTags( WorkshopUpdateHandle_t handle, const char **ppTags, int numTags )
{
	return s_pSteamUGC && s_pSteamUGC->SetItemTags( handle, ppTags, numTags );
}

bool WarsWorkshopSteam_SetItemContent( WorkshopUpdateHandle_t handle, const char *pszFolder )
{
	return s_pSteamUGC && s_pSteamUGC->SetItemContent( handle, pszFolder );
}

bool WarsWorkshopSteam_SetItemPreview( WorkshopUpdateHandle_t handle, const char *pszPreviewFile )
{
	return s_pSteamUGC && s_pSteamUGC->SetItemPreview( handle, pszPreviewFile );
}

WorkshopAPICall_t WarsWorkshopSteam_SubmitItemUpdate( WorkshopUpdateHandle_t handle, const char *pszChangeNote )
{
	return s_pSteamUGC ? s_pSteamUGC->SubmitItemUpdate( handle, pszChangeNote ) : WORKSHOP_API_CALL_INVALID;
}

int WarsWorkshopSteam_GetItemUpdateProgress( WorkshopUpdateHandle_t handle, unsigned long long *pBytesProcessed, unsigned long long *pBytesTotal )
{
	if( s_pSteamUGC )
		return s_pSteamUGC->GetItemUpdateProgress( handle, pBytesProcessed, pBytesTotal );
	if( pBytesProcessed )
		*pBytesProcessed = 0;
	if( pBytesTotal )
		*pBytesTotal = 0;
	return WORKSHOP_UPDATE_INVALID;
}

bool WarsWorkshopSteam_GetSubmitItemUpdateResult( WorkshopAPICall_t call, WorkshopCallResult_t &result )
{
	if( !s_pSteamUGC )
	{
		SetCallFailed( result );
		return true;
	}
	return s_pSteamUGC->GetSubmitItemUpdateResult( call, result );
}

//-----------------------------------------------------------------------------
// Purpose: Browsing
//-----------------------------------------------------------------------------
WorkshopQueryHandle_t WarsWorkshopSteam_CreateQueryAll( int queryType, unsigned int page )
{
	return s_pSteamUGC ? s_pSteamUGC->CreateQueryAll( queryType, page ) : WORKSHOP_QUERY_HANDLE_INVALID;
}

WorkshopQueryHandle_t WarsWorkshopSteam_CreateQueryUser( unsigned int accountID, int list, int sortOrder, unsigned int page )
{
	return s_pSteamUGC ? s_pSteamUGC->CreateQueryUser( accountID, list, sortOrder, page ) : WORKSHOP_QUERY_HANDLE_INVALID;
}

WorkshopQueryHandle_t WarsWorkshopSteam_CreateQueryDetails( WorkshopItemId_t item )
{
	return s_pSteamUGC ? s_pSteamUGC->CreateQueryDetails( item ) : WORKSHOP_QUERY_HANDLE_INVALID;
}

bool WarsWorkshopSteam_SetQuerySearchText( WorkshopQueryHandle_t handle, const char *pszText )
{
	return s_pSteamUGC && s_pSteamUGC->SetQuerySearchText( handle, pszText );
}

bool WarsWorkshopSteam_AddQueryRequiredTag( WorkshopQueryHandle_t handle, const char *pszTag )
{
	return s_pSteamUGC && s_pSteamUGC->AddQueryRequiredTag( handle, pszTag );
}

bool WarsWorkshopSteam_SetQueryRankedByTrendDays( WorkshopQueryHandle_t handle, unsigned int days )
{
	return s_pSteamUGC && s_pSteamUGC->SetQueryRankedByTrendDays( handle, days );
}

WorkshopAPICall_t WarsWorkshopSteam_SendQuery( WorkshopQueryHandle_t handle )
{
	return s_pSteamUGC ? s_pSteamUGC->SendQuery( handle ) : WORKSHOP_API_CALL_INVALID;
}

bool WarsWorkshopSteam_GetQueryCompleted( WorkshopAPICall_t call, WorkshopQueryResult_t &result )
{
	if( !s_pSteamUGC )
	{
		result.bIOFailure = true;
		result.result = WORKSHOP_RESULT_IO_FAILURE;
		result.numResults = 0;
		result.totalResults = 0;
		return true;
	}
	return s_pSteamUGC->GetQueryCompleted( call, result );
}

bool WarsWorkshopSteam_GetQueryItem( WorkshopQueryHandle_t handle, unsigned int index, WorkshopItemDetails_t &details )
{
	return s_pSteamUGC && s_pSteamUGC->GetQueryItem( handle, index, details );
}

void WarsWorkshopSteam_ReleaseQuery( WorkshopQueryHandle_t handle )
{
	if( s_pSteamUGC )
		s_pSteamUGC->ReleaseQuery( handle );
}
