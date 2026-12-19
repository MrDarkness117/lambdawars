//====== Lambda AI Works ======================================================//
//
// Purpose: Server-side handler for client-driven Python NetworkVar resync
// requests sent after full updates or Steam P2P session establishment.
//
//=============================================================================//
#ifndef WARS_PYNET_RESYNC_SERVER_H
#define WARS_PYNET_RESYNC_SERVER_H

class CHL2WarsPlayer;
class CCommand;
class INetChannelInfo;
class CSteamID;

bool WarsPyNetResync_OnClientCommand( CHL2WarsPlayer *pPlayer, const CCommand &args );
bool WarsPyNetResync_IsLocalLoopbackClient( INetChannelInfo *pNetInfo );
void WarsPyNetResync_OnP2PSessionConnectFail( const CSteamID &steamIDRemote );

#endif // WARS_PYNET_RESYNC_SERVER_H
