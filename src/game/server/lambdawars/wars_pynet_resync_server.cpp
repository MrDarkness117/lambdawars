//====== Lambda AI Works ======================================================//
//
// Purpose: Server-side handler for client-driven Python NetworkVar resync
// requests sent after full updates or Steam P2P session establishment.
//
//=============================================================================//
#include "cbase.h"
#include "wars_pynet_resync_server.h"
#include "hl2wars_player.h"
#include "igamesystem.h"
#include "inetchannelinfo.h"
#include "steam/steam_gameserver.h"

#ifdef ENABLE_PYTHON
#include "srcpy_networkvar.h"
#endif // ENABLE_PYTHON

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const double k_flPyNetResyncServerCooldown = 0.5;

class CWarsPyNetResyncServer : public CAutoGameSystem
{
public:
	CWarsPyNetResyncServer()
		: CAutoGameSystem( "CWarsPyNetResyncServer" )
	{
		ResetCooldowns();
	}

	virtual void LevelInitPreEntity()
	{
		ResetCooldowns();
	}

	bool CanResync( int iClientIdx, double now )
	{
		if ( iClientIdx < 0 || iClientIdx >= ABSOLUTE_PLAYER_LIMIT )
			return false;

		if ( now - m_flLastResyncTime[iClientIdx] < k_flPyNetResyncServerCooldown )
			return false;

		m_flLastResyncTime[iClientIdx] = now;
		return true;
	}

private:
	void ResetCooldowns()
	{
		for ( int i = 0; i < ABSOLUTE_PLAYER_LIMIT; i++ )
		{
			m_flLastResyncTime[i] = -100.0;
		}
	}

	double m_flLastResyncTime[ABSOLUTE_PLAYER_LIMIT];
};

static CWarsPyNetResyncServer s_WarsPyNetResyncServer;

bool WarsPyNetResync_OnClientCommand( CHL2WarsPlayer *pPlayer, const CCommand &args )
{
	if ( !pPlayer || args.ArgC() < 1 || V_stricmp( args[0], "wars_pynet_resync" ) != 0 )
		return false;

#if defined(USE_WARS_NETWORK) && defined(ENABLE_PYTHON)
	const int iClientIdx = pPlayer->entindex() - 1;
	if ( !s_WarsPyNetResyncServer.CanResync( iClientIdx, Plat_FloatTime() ) )
		return true;

	DevMsg( "WarsPyNetResync: Resetting Python network vars for player %s\n", pPlayer->GetPlayerName() );
	PyNetworkVarsResetClientTransmitBits( iClientIdx );
#endif // USE_WARS_NETWORK && ENABLE_PYTHON

	return true;
}

bool WarsPyNetResync_IsLocalLoopbackClient( INetChannelInfo *pNetInfo )
{
	if ( !pNetInfo )
		return false;

	if ( pNetInfo->IsLoopback() )
		return true;

	// Listen servers started via matchmaking connect the local host over UDP 127.0.0.1,
	// where INetChannelInfo::IsLoopback() is false even though client and server share
	// the same process and warsextension client message queue.
	if ( !engine || engine->IsDedicatedServer() )
		return false;

	const char *pAddr = pNetInfo->GetAddress();
	if ( !pAddr )
		return false;

	return V_strcmp( pAddr, "loopback" ) == 0 ||
		V_strcmp( pAddr, "localhost" ) == 0 ||
		V_strncmp( pAddr, "localhost:", 10 ) == 0 ||
		V_strcmp( pAddr, "127.0.0.1" ) == 0 ||
		V_strncmp( pAddr, "127.0.0.1:", 10 ) == 0;
}

void WarsPyNetResync_OnP2PSessionConnectFail( const CSteamID &steamIDRemote )
{
	if ( steamgameserverapicontext && steamgameserverapicontext->SteamGameServerNetworking() )
	{
		steamgameserverapicontext->SteamGameServerNetworking()->CloseP2PSessionWithUser( steamIDRemote );
	}
}
