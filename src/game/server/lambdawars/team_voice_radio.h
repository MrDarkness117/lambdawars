//====== Lambda AI Works ======================================================//
//
// Team-voice radio clicks.
//
// The game Python chooses the sound. This only tells it that a team-voice
// packet arrived. Proximity voice is not reported.
//
//=============================================================================//

#ifndef TEAM_VOICE_RADIO_H
#define TEAM_VOICE_RADIO_H
#ifdef _WIN32
#pragma once
#endif

class CHL2WarsPlayer;

void Wars_NoteTeamVoiceTransmit( CHL2WarsPlayer *pPlayer );

#endif
