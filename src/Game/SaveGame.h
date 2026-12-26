// SaveGame (libfmk.so, arm64): the game's saved state, a file with a version and the whole of GameSaveStruct.
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include <cstddef>

// What is saved, laid out as in the game's file (0x1f68 bytes). Numbers that would be worth changing in the file are
// stored with their bits rotated (m_bEncoded). Members named after their offset have no function that names them.
struct GameSaveStruct
{
    unsigned char m_uSoundMode;                 // 0x0000: 1 for no sound effects
    char m_szLanguage[5];                       // 0x0001
    unsigned char m_uControlMode;               // 0x0006: 0 swipe; the joystick at the 2 left, 3 centre, 4 right
    bool m_bClassicTutorialShown;               // 0x0007
    bool m_bTournamentTutorialShown;            // 0x0008
    unsigned char m_uDifficulty;                // 0x0009
    unsigned char m_uGameState;                 // 0x000a: 0 for no game left unfinished
    unsigned char m_uLastGameType;              // 0x000b
    unsigned long long m_uAdsTimer;             // 0x0010
    unsigned long long m_uFreeTrialTime;        // 0x0018
    int m_nFreeTrials;                          // 0x0020
    int m_nSocialEvents;                        // 0x0024
    int m_nSessions;                            // 0x0028: how often the game was started
    int m_nTokensBought;                        // 0x002c
    unsigned short m_uCurrentLevel;             // 0x0030: encoded
    unsigned short m_u0032;
    unsigned int m_uFruitsEaten;                // 0x0034: a bit for each kind
    unsigned int m_uFruitCount;                 // 0x0038
    unsigned int m_uGhostCount;                 // 0x003c
    int m_eLastTournamentPlay;                  // 0x0040
    bool m_bShowTournamentBadge;                // 0x0044
    unsigned long long m_uUpsellTime;           // 0x0048
    unsigned long long m_uRestoreTime;          // 0x0050
    bool m_bSuspendedGameIsOK;                  // 0x0058
    unsigned char m_u0059;
    alignas(4) unsigned char m_SuspendedGame[0x1e64];   // 0x005c: the game left unfinished, a SuspendedGame
    unsigned long long m_u1ec0;
    bool m_bEncoded;                            // 0x1ec8
    unsigned int m_uLastScores[3];              // 0x1ecc: encoded; by difficulty
    unsigned short m_uMaxLevel;                 // 0x1ed8: encoded
    unsigned char m_u1eda;
    unsigned char m_uSwipeMode;                 // 0x1edb: the sensitivity, 0 low to 2 high
    unsigned char m_uJoystickPosition;          // 0x1edc: 0 left, 1 centre, 2 right
    unsigned short m_u1ede;
    unsigned short m_u1ee0;
    int m_n1ee4;
    int m_n1ee8;
    unsigned char m_u1eec;
    int m_n1ef0;
    int m_n1ef4;
    int m_n1ef8;
    unsigned char m_u1efc;
    int m_n1f00;
    int m_n1f04;
    unsigned short m_uLivesLost;                // 0x1f08: in the last game
    unsigned char m_uRateAppOption;             // 0x1f0a
    int m_nLastViewed;                          // 0x1f0c
    unsigned char m_uRateAppEvents;             // 0x1f10
    int m_nAppVersion;                          // 0x1f14
    int m_nLastEmbeddedMaze;                    // 0x1f18
    int m_nStageSelectionMode;                  // 0x1f1c
    bool m_bFreePackPlayed;                     // 0x1f20
    bool m_b1f21;
    bool m_b1f22;
    unsigned long long m_u1f28;
    unsigned char m_u1f30;
    unsigned char m_u1f31;
    unsigned char m_u1f32;
    int m_n1f34;
    unsigned char m_u1f38;
    bool m_bFirstLaunch;                        // 0x1f39
    unsigned long long m_uFirstLaunchTime;      // 0x1f40
    bool m_b1f48;
    int m_n1f4c;
    bool m_b1f50;
    bool m_bFirstSession;                       // 0x1f51
    bool m_bPlayedAnyMaze;                      // 0x1f52
    int m_n1f54;
    int m_n1f58;
    float m_fOverscanBorder;                    // 0x1f5c
    unsigned char m_u1f60;
    bool m_bEulaSeen;                           // 0x1f61
};

static_assert(sizeof(GameSaveStruct) == 0x1f68 && offsetof(GameSaveStruct, m_SuspendedGame) == 0x5c &&
              offsetof(GameSaveStruct, m_u1ee0) == 0x1ee0 && offsetof(GameSaveStruct, m_uSwipeMode) == 0x1edb &&
              offsetof(GameSaveStruct, m_bEulaSeen) == 0x1f61, "GameSaveStruct is not laid out as the game's file");

class SaveGame
{
public:
    enum { VERSION = 2000009 };

    // what Load found
    enum {
        LOADED = 0,         // or no file: the defaults, saved
        LOADED_DEFAULTS = 3 // a file that could not be used: the same
    };

    NamcoWorksApi::Types::String m_sFileName;   // 0x00

    explicit SaveGame(NamcoWorksApi::Types::String fileName);
    void GetDefaultData(GameSaveStruct *data);
    int Load(GameSaveStruct *data);
    int Save(GameSaveStruct *data);
};
