// SaveGame, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/SaveGame.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include <cstring>

using NamcoWorksApi::Streams::RMSStream;
using NamcoWorksApi::Types::String;

// 0x330ca4
SaveGame::SaveGame(String fileName) : m_sFileName(fileName)
{
}

// 0x2cabec: the rest is 0
void SaveGame::GetDefaultData(GameSaveStruct *data)
{
    memset(data, 0, sizeof(GameSaveStruct));
    strcpy(data->m_szLanguage, "en");
    data->m_uDifficulty = 2;
    data->m_nFreeTrials = -1;
    data->m_eLastTournamentPlay = -1;
    data->m_bEncoded = true;
    data->m_uSwipeMode = 1;
    data->m_uJoystickPosition = 1;
    data->m_n1ee8 = -1;
    data->m_nLastViewed = -1;
    data->m_b1f21 = true;
    data->m_b1f22 = true;
    data->m_bFirstLaunch = true;
    data->m_b1f48 = true;
    data->m_b1f50 = true;
    data->m_bFirstSession = true;
}

// 0x382e10. (The game also converts the files of its earlier versions, and the settings of the version before them.
// Here a file of another version gives the defaults.)
int SaveGame::Load(GameSaveStruct *data)
{
    RMSStream stream(m_sFileName.c_str());
    bool exists = stream.Open(RMSStream::OPEN_READ);
    if (exists) {
        bool complete = stream.Size() == (int)sizeof(int) + (int)sizeof(GameSaveStruct) && stream.ReadInt32() == VERSION &&
                        stream.ReadBuffer(data, sizeof(GameSaveStruct)) == (int)sizeof(GameSaveStruct);
        stream.Close();
        if (complete)
            return LOADED;
    }
    GetDefaultData(data);
    Save(data);
    return exists ? LOADED_DEFAULTS : LOADED;
}

// 0x333e38: 0 when it was saved
int SaveGame::Save(GameSaveStruct *data)
{
    RMSStream stream(m_sFileName.c_str());
    if (!stream.Open(RMSStream::OPEN_WRITE))
        return 2;
    stream.WriteInt32(VERSION);
    stream.WriteBuffer(data, sizeof(GameSaveStruct));
    stream.Close();
    return 0;
}
