//====== Lambda AI Works ======================================================//
//
// Purpose: Client-driven resync requests for Python networked variables after
// full updates, entity recreations, and Steam P2P session establishment.
// Eliminates the race condition between Source UDP full updates and Steam P2P
// Python variable packets without blocking SendP2PPacket.
//
//=============================================================================//
#include "cbase.h"
#include "wars_pynet_resync_client.h"
#include "c_hl2wars_player.h"
#include "c_unit_base.h"
#include "unit_base_shared.h"
#include "igamesystem.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const double k_flPyNetResyncClientCooldown = 0.75;

class CWarsPyNetResyncClient : public CAutoGameSystemPerFrame
{
public:
	CWarsPyNetResyncClient()
		: CAutoGameSystemPerFrame( "CWarsPyNetResyncClient" )
		, m_bPendingResync( false )
		, m_flLastRequestTime( -100.0 )
	{
		ResetState();
	}

	virtual void LevelInitPreEntity()
	{
		ResetState();
	}

	virtual void LevelShutdownPreEntity()
	{
		ResetState();
	}

	virtual void Update( float frametime )
	{
		if ( !m_bPendingResync )
			return;

		if ( !engine || !engine->IsInGame() )
			return;

		if ( engine->IsPlayingDemo() || engine->IsHLTV() )
		{
			m_bPendingResync = false;
			return;
		}

		const double now = Plat_FloatTime();
		if ( now - m_flLastRequestTime < k_flPyNetResyncClientCooldown )
			return;

		m_bPendingResync = false;
		m_flLastRequestTime = now;
		engine->ServerCmd( "wars_pynet_resync" );
	}

	void RequestResync()
	{
		m_bPendingResync = true;
	}

	void OnUnitCreated( C_UnitBase *pUnit )
	{
		const int idx = pUnit->entindex();
		if ( idx < 0 || idx >= MAX_EDICTS )
			return;

		const int serial = pUnit->GetRefEHandle().GetSerialNumber();
		if ( m_LastKnownSerial[idx] == serial )
		{
			// Same server entity recreated on client (Full Update / network reset).
			m_bPendingResync = true;
		}
		m_LastKnownSerial[idx] = serial;
	}

private:
	void ResetState()
	{
		for ( int i = 0; i < MAX_EDICTS; i++ )
		{
			m_LastKnownSerial[i] = -1;
		}
		m_bPendingResync = false;
		m_flLastRequestTime = -100.0;
	}

	int m_LastKnownSerial[MAX_EDICTS];
	bool m_bPendingResync;
	double m_flLastRequestTime;
};

static CWarsPyNetResyncClient s_WarsPyNetResyncClient;

void WarsPyNetResync_OnPlayerDataChanged( C_HL2WarsPlayer *pPlayer, DataUpdateType_t updateType )
{
	if ( updateType != DATA_UPDATE_CREATED || !pPlayer )
		return;

	if ( !engine || pPlayer->entindex() != engine->GetLocalPlayer() )
		return;

	s_WarsPyNetResyncClient.RequestResync();
}

void WarsPyNetResync_OnUnitDataChanged( C_UnitBase *pUnit, DataUpdateType_t updateType )
{
	if ( updateType != DATA_UPDATE_CREATED || !pUnit )
		return;

	s_WarsPyNetResyncClient.OnUnitCreated( pUnit );
}

void WarsPyNetResync_OnP2PSessionAccepted()
{
	if ( engine && engine->IsInGame() )
	{
		s_WarsPyNetResyncClient.RequestResync();
	}
}

void WarsPyNetResync_OnP2PSessionConnectFail( const CSteamID &steamIDRemote )
{
	if ( steamapicontext && steamapicontext->SteamNetworking() )
	{
		steamapicontext->SteamNetworking()->CloseP2PSessionWithUser( steamIDRemote );
	}

	if ( engine && engine->IsInGame() )
	{
		s_WarsPyNetResyncClient.RequestResync();
	}
}
