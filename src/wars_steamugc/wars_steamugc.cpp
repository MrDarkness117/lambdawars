//====== Copyright © Sandern Corporation, All rights reserved. ===========//
//
// Purpose: wars_steamugc.dll: access to a current ISteamUGC (Steam Workshop)
//			interface. See wars_steamugc_interface.h for why this is a dll of
//			its own.
//
// The engine uses a 2010-era steam_api.dll whose headers have no usable
// ISteamUGC, and we cannot replace it because the engine is built against it.
// Its ISteamClient can still return any interface version the Steam client
// supports (ISteamClient::GetISteamGenericInterface), so wars_workshop.cpp
// requests the current ISteamUGC and ISteamUtils through it. All communication
// with Steam goes through the engine's steam api, as the Steamworks SDK Access
// Agreement requires (no direct access to steamclient.dll), and the engine's
// steam_api.dll keeps dispatching the callbacks.
//
// This file only uses those interfaces, so it is built against the headers of
// Steamworks SDK 1.65 in public/steamworks_ugc. It must not include cbase.h or
// any of the old steam headers. The new headers are wrapped in their own
// namespace so their classes cannot clash with the plain types of
// wars_workshop_steam.h.
//
//=============================================================================//

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stddef.h>
#include <stdio.h>

namespace WarsSteamworks
{
#include "steamworks_ugc/isteamugc.h"
#include "steamworks_ugc/isteamutils.h"
}

#include "wars_steamugc_interface.h"

using namespace WarsSteamworks;

//-----------------------------------------------------------------------------
// Purpose: One instance per caller (client.dll, server.dll)
//-----------------------------------------------------------------------------
class CWarsSteamUGC : public IWarsSteamUGC
{
public:
	CWarsSteamUGC() : m_pSteamUGC( NULL ), m_pSteamUtils( NULL )
	{
		SetError( "Not initialized" );
	}

	virtual void Release() { delete this; }

	virtual const char *GetUGCInterfaceVersion();
	virtual const char *GetUtilsInterfaceVersion();
	virtual bool Init( void *pSteamUGC, void *pSteamUtils );
	virtual void Shutdown();
	virtual unsigned int GetAppID();
	virtual bool InitWorkshopForGameServer( unsigned int workshopDepotID, const char *pszFolder );
	virtual bool IsAvailable();
	virtual const char *GetError();

	virtual int GetNumSubscribedItems();
	virtual int GetSubscribedItems( WorkshopItemId_t *pItems, int maxItems );
	virtual unsigned int GetItemState( WorkshopItemId_t item );
	virtual bool GetItemInstallInfo( WorkshopItemId_t item, char *pszFolder, int folderSize, unsigned long long *pSizeOnDisk, unsigned int *pTimeStamp );
	virtual bool GetItemDownloadInfo( WorkshopItemId_t item, unsigned long long *pBytesDownloaded, unsigned long long *pBytesTotal );
	virtual bool DownloadItem( WorkshopItemId_t item, bool bHighPriority );
	virtual bool SubscribeItem( WorkshopItemId_t item );
	virtual bool UnsubscribeItem( WorkshopItemId_t item );

	virtual WorkshopAPICall_t CreateItem();
	virtual bool GetCreateItemResult( WorkshopAPICall_t call, WorkshopCallResult_t &result );
	virtual WorkshopUpdateHandle_t StartItemUpdate( WorkshopItemId_t item );
	virtual bool SetItemTitle( WorkshopUpdateHandle_t handle, const char *pszTitle );
	virtual bool SetItemDescription( WorkshopUpdateHandle_t handle, const char *pszDescription );
	virtual bool SetItemVisibility( WorkshopUpdateHandle_t handle, int visibility );
	virtual bool SetItemTags( WorkshopUpdateHandle_t handle, const char **ppTags, int numTags );
	virtual bool SetItemContent( WorkshopUpdateHandle_t handle, const char *pszFolder );
	virtual bool SetItemPreview( WorkshopUpdateHandle_t handle, const char *pszPreviewFile );
	virtual WorkshopAPICall_t SubmitItemUpdate( WorkshopUpdateHandle_t handle, const char *pszChangeNote );
	virtual int GetItemUpdateProgress( WorkshopUpdateHandle_t handle, unsigned long long *pBytesProcessed, unsigned long long *pBytesTotal );
	virtual bool GetSubmitItemUpdateResult( WorkshopAPICall_t call, WorkshopCallResult_t &result );

	virtual WorkshopQueryHandle_t CreateQueryAll( int queryType, unsigned int page );
	virtual WorkshopQueryHandle_t CreateQueryUser( unsigned int accountID, int list, int sortOrder, unsigned int page );
	virtual WorkshopQueryHandle_t CreateQueryDetails( WorkshopItemId_t item );
	virtual bool SetQuerySearchText( WorkshopQueryHandle_t handle, const char *pszText );
	virtual bool AddQueryRequiredTag( WorkshopQueryHandle_t handle, const char *pszTag );
	virtual bool SetQueryRankedByTrendDays( WorkshopQueryHandle_t handle, unsigned int days );
	virtual WorkshopAPICall_t SendQuery( WorkshopQueryHandle_t handle );
	virtual bool GetQueryCompleted( WorkshopAPICall_t call, WorkshopQueryResult_t &result );
	virtual bool GetQueryItem( WorkshopQueryHandle_t handle, unsigned int index, WorkshopItemDetails_t &details );
	virtual void ReleaseQuery( WorkshopQueryHandle_t handle );

private:
	void SetError( const char *pError );
	template< class T >
	bool GetCallResult( WorkshopAPICall_t call, T &data, bool &bIOFailure );
	WorkshopQueryHandle_t InitQuery( UGCQueryHandle_t handle );

	ISteamUGC *m_pSteamUGC;
	// Used to poll the results of asynchronous calls instead of registering call results
	ISteamUtils *m_pSteamUtils;
	char m_szError[256];
};

//-----------------------------------------------------------------------------
// Purpose: The only export of the dll
//-----------------------------------------------------------------------------
extern "C" __declspec(dllexport) IWarsSteamUGC *WarsSteamUGC_Create( const char *pszVersion )
{
	if( !pszVersion || strcmp( pszVersion, WARS_STEAMUGC_INTERFACE_VERSION ) != 0 )
		return NULL;
	return new CWarsSteamUGC;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CWarsSteamUGC::SetError( const char *pError )
{
	_snprintf_s( m_szError, sizeof( m_szError ), _TRUNCATE, "%s", pError );
}

//-----------------------------------------------------------------------------
// Purpose: Interface versions of the headers this file is built against
//-----------------------------------------------------------------------------
const char *CWarsSteamUGC::GetUGCInterfaceVersion()
{
	return STEAMUGC_INTERFACE_VERSION;
}

const char *CWarsSteamUGC::GetUtilsInterfaceVersion()
{
	return STEAMUTILS_INTERFACE_VERSION;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::Init( void *pSteamUGC, void *pSteamUtils )
{
	if( m_pSteamUGC )
		return true;

	if( !pSteamUGC || !pSteamUtils )
	{
		char szError[256];
		_snprintf_s( szError, sizeof( szError ), _TRUNCATE, "Steam does not provide %s or %s (is Steam running and up to date?)",
			STEAMUGC_INTERFACE_VERSION, STEAMUTILS_INTERFACE_VERSION );
		SetError( szError );
		return false;
	}

	m_pSteamUGC = (ISteamUGC *)pSteamUGC;
	m_pSteamUtils = (ISteamUtils *)pSteamUtils;
	SetError( "" );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: The interfaces belong to the engine's Steam connection, which the
//			engine shuts down itself.
//-----------------------------------------------------------------------------
void CWarsSteamUGC::Shutdown()
{
	m_pSteamUGC = NULL;
	m_pSteamUtils = NULL;
	SetError( "Shut down" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::IsAvailable()
{
	return m_pSteamUGC != NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CWarsSteamUGC::GetError()
{
	return m_szError;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CWarsSteamUGC::GetNumSubscribedItems()
{
	if( !m_pSteamUGC )
		return 0;
	return (int)m_pSteamUGC->GetNumSubscribedItems();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CWarsSteamUGC::GetSubscribedItems( WorkshopItemId_t *pItems, int maxItems )
{
	if( !m_pSteamUGC || !pItems || maxItems <= 0 )
		return 0;
	return (int)m_pSteamUGC->GetSubscribedItems( pItems, (uint32)maxItems );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
unsigned int CWarsSteamUGC::GetItemState( WorkshopItemId_t item )
{
	if( !m_pSteamUGC )
		return WORKSHOP_ITEM_NONE;
	return m_pSteamUGC->GetItemState( item );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::GetItemInstallInfo( WorkshopItemId_t item, char *pszFolder, int folderSize, unsigned long long *pSizeOnDisk, unsigned int *pTimeStamp )
{
	if( !m_pSteamUGC || !pszFolder || folderSize <= 0 )
		return false;

	uint64 sizeOnDisk = 0;
	uint32 timeStamp = 0;
	if( !m_pSteamUGC->GetItemInstallInfo( item, &sizeOnDisk, pszFolder, (uint32)folderSize, &timeStamp ) )
		return false;

	if( pSizeOnDisk )
		*pSizeOnDisk = sizeOnDisk;
	if( pTimeStamp )
		*pTimeStamp = timeStamp;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::GetItemDownloadInfo( WorkshopItemId_t item, unsigned long long *pBytesDownloaded, unsigned long long *pBytesTotal )
{
	if( !m_pSteamUGC )
		return false;

	uint64 bytesDownloaded = 0;
	uint64 bytesTotal = 0;
	if( !m_pSteamUGC->GetItemDownloadInfo( item, &bytesDownloaded, &bytesTotal ) )
		return false;

	if( pBytesDownloaded )
		*pBytesDownloaded = bytesDownloaded;
	if( pBytesTotal )
		*pBytesTotal = bytesTotal;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::DownloadItem( WorkshopItemId_t item, bool bHighPriority )
{
	if( !m_pSteamUGC )
		return false;
	return m_pSteamUGC->DownloadItem( item, bHighPriority );
}

//-----------------------------------------------------------------------------
// Purpose: Subscribing is asynchronous. The result is not tracked; callers
//			poll WarsWorkshopSteam_GetItemState instead.
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::SubscribeItem( WorkshopItemId_t item )
{
	if( !m_pSteamUGC )
		return false;
	return m_pSteamUGC->SubscribeItem( item ) != k_uAPICallInvalid;
}

//-----------------------------------------------------------------------------
// Purpose: Polls an asynchronous call. Returns false while still pending.
//-----------------------------------------------------------------------------
template< class T >
bool CWarsSteamUGC::GetCallResult( WorkshopAPICall_t call, T &data, bool &bIOFailure )
{
	bIOFailure = false;
	if( !m_pSteamUtils || call == k_uAPICallInvalid )
	{
		bIOFailure = true;
		return true;
	}

	bool bFailed = false;
	if( !m_pSteamUtils->IsAPICallCompleted( call, &bFailed ) )
		return false;

	if( bFailed || !m_pSteamUtils->GetAPICallResult( call, &data, sizeof( data ), T::k_iCallback, &bFailed ) || bFailed )
		bIOFailure = true;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
WorkshopAPICall_t CWarsSteamUGC::CreateItem()
{
	if( !m_pSteamUGC )
		return k_uAPICallInvalid;
	return m_pSteamUGC->CreateItem( m_pSteamUtils->GetAppID(), k_EWorkshopFileTypeCommunity );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::GetCreateItemResult( WorkshopAPICall_t call, WorkshopCallResult_t &result )
{
	CreateItemResult_t data;
	memset( &data, 0, sizeof( data ) );
	if( !GetCallResult( call, data, result.bIOFailure ) )
		return false;

	result.result = result.bIOFailure ? k_EResultIOFailure : data.m_eResult;
	result.item = data.m_nPublishedFileId;
	result.bNeedsLegalAgreement = data.m_bUserNeedsToAcceptWorkshopLegalAgreement;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
WorkshopUpdateHandle_t CWarsSteamUGC::StartItemUpdate( WorkshopItemId_t item )
{
	if( !m_pSteamUGC )
		return k_UGCUpdateHandleInvalid;
	return m_pSteamUGC->StartItemUpdate( m_pSteamUtils->GetAppID(), item );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::SetItemTitle( WorkshopUpdateHandle_t handle, const char *pszTitle )
{
	return m_pSteamUGC && m_pSteamUGC->SetItemTitle( handle, pszTitle );
}

bool CWarsSteamUGC::SetItemDescription( WorkshopUpdateHandle_t handle, const char *pszDescription )
{
	return m_pSteamUGC && m_pSteamUGC->SetItemDescription( handle, pszDescription );
}

bool CWarsSteamUGC::SetItemVisibility( WorkshopUpdateHandle_t handle, int visibility )
{
	return m_pSteamUGC && m_pSteamUGC->SetItemVisibility( handle, (ERemoteStoragePublishedFileVisibility)visibility );
}

bool CWarsSteamUGC::SetItemTags( WorkshopUpdateHandle_t handle, const char **ppTags, int numTags )
{
	if( !m_pSteamUGC )
		return false;
	SteamParamStringArray_t tags;
	tags.m_ppStrings = ppTags;
	tags.m_nNumStrings = numTags;
	return m_pSteamUGC->SetItemTags( handle, &tags );
}

bool CWarsSteamUGC::SetItemContent( WorkshopUpdateHandle_t handle, const char *pszFolder )
{
	return m_pSteamUGC && m_pSteamUGC->SetItemContent( handle, pszFolder );
}

bool CWarsSteamUGC::SetItemPreview( WorkshopUpdateHandle_t handle, const char *pszPreviewFile )
{
	return m_pSteamUGC && m_pSteamUGC->SetItemPreview( handle, pszPreviewFile );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
WorkshopAPICall_t CWarsSteamUGC::SubmitItemUpdate( WorkshopUpdateHandle_t handle, const char *pszChangeNote )
{
	if( !m_pSteamUGC )
		return k_uAPICallInvalid;
	return m_pSteamUGC->SubmitItemUpdate( handle, pszChangeNote );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CWarsSteamUGC::GetItemUpdateProgress( WorkshopUpdateHandle_t handle, unsigned long long *pBytesProcessed, unsigned long long *pBytesTotal )
{
	uint64 bytesProcessed = 0;
	uint64 bytesTotal = 0;
	int status = m_pSteamUGC ? m_pSteamUGC->GetItemUpdateProgress( handle, &bytesProcessed, &bytesTotal ) : k_EItemUpdateStatusInvalid;
	if( pBytesProcessed )
		*pBytesProcessed = bytesProcessed;
	if( pBytesTotal )
		*pBytesTotal = bytesTotal;
	return status;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::GetSubmitItemUpdateResult( WorkshopAPICall_t call, WorkshopCallResult_t &result )
{
	SubmitItemUpdateResult_t data;
	memset( &data, 0, sizeof( data ) );
	if( !GetCallResult( call, data, result.bIOFailure ) )
		return false;

	result.result = result.bIOFailure ? k_EResultIOFailure : data.m_eResult;
	result.item = data.m_nPublishedFileId;
	result.bNeedsLegalAgreement = data.m_bUserNeedsToAcceptWorkshopLegalAgreement;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Unsubscribing is asynchronous, the result is not tracked. The
//			content is removed by Steam after the game quits.
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::UnsubscribeItem( WorkshopItemId_t item )
{
	if( !m_pSteamUGC )
		return false;
	return m_pSteamUGC->UnsubscribeItem( item ) != k_uAPICallInvalid;
}

//-----------------------------------------------------------------------------
// Purpose: Applies the settings shared by all queries
//-----------------------------------------------------------------------------
WorkshopQueryHandle_t CWarsSteamUGC::InitQuery( UGCQueryHandle_t handle )
{
	if( handle == k_UGCQueryHandleInvalid )
		return WORKSHOP_QUERY_HANDLE_INVALID;

	// Full descriptions are shown in the item details
	m_pSteamUGC->SetReturnLongDescription( handle, true );
	// Allows switching back and forth between pages without new requests
	m_pSteamUGC->SetAllowCachedResponse( handle, 60 );
	return handle;
}

//-----------------------------------------------------------------------------
// Purpose: Query over all items of this game. Page numbers start at 1.
//-----------------------------------------------------------------------------
WorkshopQueryHandle_t CWarsSteamUGC::CreateQueryAll( int queryType, unsigned int page )
{
	if( !m_pSteamUGC )
		return WORKSHOP_QUERY_HANDLE_INVALID;

	AppId_t appID = m_pSteamUtils->GetAppID();
	return InitQuery( m_pSteamUGC->CreateQueryAllUGCRequest( (EUGCQuery)queryType, k_EUGCMatchingUGCType_Items, appID, appID, page ) );
}

//-----------------------------------------------------------------------------
// Purpose: Query over a list of a user, like their subscribed or published items
//-----------------------------------------------------------------------------
WorkshopQueryHandle_t CWarsSteamUGC::CreateQueryUser( unsigned int accountID, int list, int sortOrder, unsigned int page )
{
	if( !m_pSteamUGC )
		return WORKSHOP_QUERY_HANDLE_INVALID;

	AppId_t appID = m_pSteamUtils->GetAppID();
	return InitQuery( m_pSteamUGC->CreateQueryUserUGCRequest( accountID, (EUserUGCList)list, k_EUGCMatchingUGCType_Items,
		(EUserUGCListSortOrder)sortOrder, appID, appID, page ) );
}

WorkshopQueryHandle_t CWarsSteamUGC::CreateQueryDetails( WorkshopItemId_t item )
{
	if( !m_pSteamUGC )
		return WORKSHOP_QUERY_HANDLE_INVALID;

	PublishedFileId_t publishedFileID = item;
	return InitQuery( m_pSteamUGC->CreateQueryUGCDetailsRequest( &publishedFileID, 1 ) );
}

bool CWarsSteamUGC::SetQuerySearchText( WorkshopQueryHandle_t handle, const char *pszText )
{
	return m_pSteamUGC && m_pSteamUGC->SetSearchText( handle, pszText );
}

bool CWarsSteamUGC::AddQueryRequiredTag( WorkshopQueryHandle_t handle, const char *pszTag )
{
	return m_pSteamUGC && m_pSteamUGC->AddRequiredTag( handle, pszTag );
}

bool CWarsSteamUGC::SetQueryRankedByTrendDays( WorkshopQueryHandle_t handle, unsigned int days )
{
	return m_pSteamUGC && m_pSteamUGC->SetRankedByTrendDays( handle, days );
}

WorkshopAPICall_t CWarsSteamUGC::SendQuery( WorkshopQueryHandle_t handle )
{
	if( !m_pSteamUGC )
		return k_uAPICallInvalid;
	return m_pSteamUGC->SendQueryUGCRequest( handle );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::GetQueryCompleted( WorkshopAPICall_t call, WorkshopQueryResult_t &result )
{
	SteamUGCQueryCompleted_t data;
	memset( &data, 0, sizeof( data ) );
	if( !GetCallResult( call, data, result.bIOFailure ) )
		return false;

	result.result = result.bIOFailure ? k_EResultIOFailure : data.m_eResult;
	result.numResults = data.m_unNumResultsReturned;
	result.totalResults = data.m_unTotalMatchingResults;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::GetQueryItem( WorkshopQueryHandle_t handle, unsigned int index, WorkshopItemDetails_t &details )
{
	if( !m_pSteamUGC )
		return false;

	// Large structure (full description), so not on the stack
	SteamUGCDetails_t *pData = new SteamUGCDetails_t;
	bool bSuccess = m_pSteamUGC->GetQueryUGCResult( handle, index, pData ) && pData->m_eResult == k_EResultOK;
	if( bSuccess )
	{
		memset( &details, 0, sizeof( details ) );
		details.item = pData->m_nPublishedFileId;
		strncpy_s( details.szTitle, sizeof( details.szTitle ), pData->m_rgchTitle, _TRUNCATE );
		strncpy_s( details.szDescription, sizeof( details.szDescription ), pData->m_rgchDescription, _TRUNCATE );
		strncpy_s( details.szTags, sizeof( details.szTags ), pData->m_rgchTags, _TRUNCATE );
		details.ownerSteamID = pData->m_ulSteamIDOwner;
		details.timeCreated = pData->m_rtimeCreated;
		details.timeUpdated = pData->m_rtimeUpdated;
		details.votesUp = pData->m_unVotesUp;
		details.votesDown = pData->m_unVotesDown;
		details.score = pData->m_flScore;
		details.fileSize = pData->m_ulTotalFilesSize ? pData->m_ulTotalFilesSize : (unsigned long long)pData->m_nFileSize;
		details.visibility = pData->m_eVisibility;
		details.bBanned = pData->m_bBanned;

		if( !m_pSteamUGC->GetQueryUGCPreviewURL( handle, index, details.szPreviewURL, sizeof( details.szPreviewURL ) ) )
			details.szPreviewURL[0] = '\0';

		uint64 subscriptions = 0;
		if( m_pSteamUGC->GetQueryUGCStatistic( handle, index, k_EItemStatistic_NumUniqueSubscriptions, &subscriptions ) )
			details.subscriptions = subscriptions;
	}
	delete pData;
	return bSuccess;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CWarsSteamUGC::ReleaseQuery( WorkshopQueryHandle_t handle )
{
	if( m_pSteamUGC && handle != WORKSHOP_QUERY_HANDLE_INVALID )
		m_pSteamUGC->ReleaseQueryUGCRequest( handle );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
unsigned int CWarsSteamUGC::GetAppID()
{
	return m_pSteamUtils ? m_pSteamUtils->GetAppID() : 0;
}

//-----------------------------------------------------------------------------
// Purpose: Game servers have no subscriptions, items are downloaded on request
//			into the given folder.
//-----------------------------------------------------------------------------
bool CWarsSteamUGC::InitWorkshopForGameServer( unsigned int workshopDepotID, const char *pszFolder )
{
	if( !m_pSteamUGC )
		return false;
	return m_pSteamUGC->BInitWorkshopForGameServer( workshopDepotID, pszFolder );
}
