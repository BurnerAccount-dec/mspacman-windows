// LeaderboardSpecific, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/LeaderboardSpecific.h"
#include "Game/SaveGame.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include <algorithm>
#include <functional>

using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorksApi::Streams::RMSStream;

LeaderboardSpecific *LeaderboardSpecific::m_pKernelModuleInst;
ClassDesc *LeaderboardSpecific::CD;
const char *LeaderboardSpecific::m_szFileName = "mspacman3.sav";

// 0x42e388, with Init (0x42df90)
LeaderboardSpecific::LeaderboardSpecific()
{
    m_pKernelModuleInst = this;
}

// 0x42e1e0
LeaderboardSpecific::~LeaderboardSpecific()
{
    m_pKernelModuleInst = nullptr;
}

// 0x42e3e4
void *LeaderboardSpecific::InstantiateClass()
{
    return new LeaderboardSpecific();
}

// 0x2b390c
ClassDesc *LeaderboardSpecific::GetCD()
{
    return CD;
}

// 0x363750
bool LeaderboardSpecific::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x359210
bool LeaderboardSpecific::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// no function of its own in the game
int LeaderboardSpecific::Start()
{
    Load();
    return 1;
}

// 0x405c44: 0 when there is none yet
unsigned int LeaderboardSpecific::GetHighScore(int board)
{
    return m_Scores[board].empty() ? 0 : m_Scores[board][0];
}

// 0x37a4dc, with Insert (0x37a35c)
void LeaderboardSpecific::SetScore(int board, unsigned int score)
{
    std::vector<unsigned int> &scores = m_Scores[board];
    scores.insert(std::upper_bound(scores.begin(), scores.end(), score, std::greater<unsigned int>()), score);
    if (SCORES < scores.size())
        scores.pop_back();
}

// 0x323c70: kept at once
void LeaderboardSpecific::RegisterScore(int board, unsigned int score)
{
    SetScore(board, score);
    Save();
}

// 0x379f04: a version, the number of lists, and for each the number of its scores and those, turned by three bits
bool LeaderboardSpecific::Load()
{
    RMSStream stream(m_szFileName);
    if (!stream.Open(RMSStream::OPEN_READ))
        return false;
    int size = stream.Size();
    stream.ReadUInt32();
    int boards = std::min((int)stream.ReadUInt32(), (int)BOARDS);
    for (int board = 0; board < boards && stream.Pos() < size; board++) {
        int count = (int)stream.ReadUInt32();
        for (int i = 0; i < count && stream.Pos() < size; i++) {
            unsigned int value = stream.ReadUInt32();
            unsigned int score = value << 3 | value >> 29;
            if (score != 0)
                SetScore(board, score);
        }
    }
    stream.Close();
    return true;
}

// 0x334378
void LeaderboardSpecific::Save()
{
    RMSStream stream(m_szFileName);
    if (!stream.Open(RMSStream::OPEN_WRITE))
        return;
    stream.WriteUInt32(SaveGame::VERSION);
    stream.WriteUInt32(BOARDS);
    for (const std::vector<unsigned int> &scores : m_Scores) {
        stream.WriteUInt32(SCORES);
        for (size_t i = 0; i < SCORES; i++) {
            unsigned int score = i < scores.size() ? scores[i] : 0;
            stream.WriteUInt32(score >> 3 | score << 29);
        }
    }
    stream.Close();
}
