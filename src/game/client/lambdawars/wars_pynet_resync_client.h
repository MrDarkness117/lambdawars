//====== Lambda AI Works ======================================================//
//
// Purpose: Client-driven resync requests for Python networked variables after
// full updates, entity recreations, and Steam P2P session establishment.
// Eliminates the race condition between Source UDP full updates and Steam P2P
// Python variable packets without blocking SendP2PPacket.
//
//=============================================================================//
#ifndef WARS_PYNET_RESYNC_CLIENT_H
#define WARS_PYNET_RESYNC_CLIENT_H

#include "iclientnetworkable.h"

class C_HL2WarsPlayer;
class C_UnitBase;
class CSteamID;

void WarsPyNetResync_OnPlayerDataChanged( C_HL2WarsPlayer *pPlayer, DataUpdateType_t updateType );
void WarsPyNetResync_OnUnitDataChanged( C_UnitBase *pUnit, DataUpdateType_t updateType );
void WarsPyNetResync_OnP2PSessionAccepted();
void WarsPyNetResync_OnP2PSessionConnectFail( const CSteamID &steamIDRemote );

#endif // WARS_PYNET_RESYNC_CLIENT_H
