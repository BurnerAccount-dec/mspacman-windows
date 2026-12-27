// CProgressData, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/CProgressData.h"
#include "Game/PacManTEWindow.h"
#include "Mods/ModFolder.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Text/JSON.h"

using NamcoWorks::System::JSON::JSONValue;
using NamcoWorks::System::Resources::ResourceItem;
using NamcoWorks::System::Resources::ResourceManager;
using NamcoWorksApi::Types::String;

const char CProgressData::FIRST_MAZE[] = "generic/mazes/mspacman_nbnr_01.xml";

CProgressData *CProgressData::m_pInstance;

// 0x41b7a8
CProgressData::CProgressData() : m_nLoopStart(0), m_nStageMazes(0), m_nStages(256), m_GhostScores{200, 400, 800, 1600}, m_nLives(3),
      m_bMoreExtraLives(false), m_nExtraLifeScore(10000), m_nChangeScale(16), m_bSmoothTiles(false), m_nTimeScale(269), m_nStepTime(108)
{
    m_pInstance = this;
    SetDefaultStageInfos();
}

// 0x41aec0
CProgressData::~CProgressData()
{
    m_pInstance = nullptr;
}

// 0x2c2de4
CProgressData *CProgressData::GetInstance()
{
    return m_pInstance;
}

// 0x41b5b4: the first maze for every stage
void CProgressData::SetDefaultStageInfos()
{
    m_Mazes.assign(1, String(FIRST_MAZE));
    m_Stages.assign(1, { 20, 120, 40, 7, 17, 32, true, 0, { { String("ID1_CHERRIES"), 100 } }, { 70, 170 } });
    m_nStageMazes = 1;
    m_SpecialStages.clear();
}

// 0x41d104. (New: the file's text can be had, too.)
bool CProgressData::LoadProgressFromFile(const char *fileName, std::string *copy)
{
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources == nullptr)
        return false;
    NamcoWorks::System::IO::FileDescriptor file(fileName, NamcoWorks::System::IO::FILE_TYPE_TEXT);
    ResourceItem *item = resources->GetResource(file);
    if (item == nullptr || item->m_pData == nullptr)
        return false;
    std::string text((char *)item->m_pData->m_pData, (size_t)item->m_pData->m_nDataSize);
    ParseProcessDataFile(text.c_str());
    if (copy != nullptr)
        *copy = text;
    return true;
}

// parts of 0x41bf0c
static std::vector<int> ReadValues(const JSONValue *list, const std::vector<int> &missing)
{
    if (list == nullptr)
        return missing;
    std::vector<int> values;
    for (const auto &item : list->m_Items)
        values.push_back(item.second.GetInt("VALUE", 0));
    return values;
}

// a stage's fruit, or any of those in the list for all stages
static std::vector<CProgressData::Fruit> ReadFruits(const JSONValue &stage, const std::vector<CProgressData::Fruit> &random,
                                                    const std::vector<CProgressData::Fruit> &missing)
{
    std::string name = stage.GetString("FRUIT_NAME", "");
    if (name.empty())
        return missing;
    if (name == "RANDOM_FRUIT")
        return random.empty() ? missing : random;
    return { { String(name.c_str()), stage.GetInt("FRUIT_SCORE", missing[0].m_nScore) } };
}

// part of 0x41bf0c: a stage's own settings, or those for all stages
static CProgressData::Stage ReadStage(const JSONValue &stage, const CProgressData::Stage &forAll, const std::vector<CProgressData::Fruit> &random)
{
    int difficulty = stage.GetInt("DIFFICULTY_FROM_STAGE_0_TO_20", forAll.m_nDifficulty);
    return {
        difficulty < 0 ? 0 : 20 < difficulty ? 20 : difficulty,
        stage.GetInt("REMAINING_PELLETS_FIRST_DIFF_FLAG", forAll.m_nFewPellets),
        stage.GetInt("REMAINING_PELLETS_SECOND_DIFF_FLAG", forAll.m_nFewestPellets),
        stage.GetInt("EATEN_PELLETS_AFTER_DEAD_SET_PINK_EXITING_HOME", forAll.m_nPinkyAfterDeath),
        stage.GetInt("EATEN_PELLETS_AFTER_DEAD_SET_BLUE_GOING_TO_CENTER_OF_HOME", forAll.m_nInkyAfterDeath),
        stage.GetInt("EATEN_PELLETS_AFTER_DEAD_RESET_EASIER_FLAG", forAll.m_nClydeAfterDeath),
        stage.GetBool("REST_MODE", forAll.m_bRestMode),
        stage.GetInt("COFFEEBREAK_TYPE", 0),
        ReadFruits(stage, random, forAll.m_Fruits),
        ReadValues(stage.GetItem("FRUIT_SHOW_AFTER_X_EATEN_PELLETS"), forAll.m_FruitShownAfter),
        stage.GetBool("FRUIT_FROM_NEST", forAll.m_bFruitFromNest),
    };
}

// part of 0x41bf0c: the mazes, the pellets, the lives, the monsters, the fruits, the scenes and the speed
void CProgressData::ParseProcessDataFile(const char *text)
{
    JSONValue root;
    if (!JSONValue::Parse(text, root))
        return;
    m_nStages = root.GetInt("NUMBER_OF_STAGES", 256);
    m_Pellets = {
        { TILE_PELLET, root.GetInt("PELLET_SMALL_SCORE", 10), root.GetInt("PELLET_SMALL_MOVEMENT_DELAY", 1) },
        { TILE_POWER_PELLET, root.GetInt("PELLET_POWER_SCORE", 50), root.GetInt("PELLET_POWER_MOVEMENT_DELAY", 6) },
        { TILE_FAT_PELLET, root.GetInt("PELLET_FAT_SCORE", 20), root.GetInt("PELLET_FAT_MOVEMENT_DELAY", 2) },
        { TILE_FAST_PELLET, root.GetInt("PELLET_FAST_SCORE", 30), root.GetInt("PELLET_FAST_MOVEMENT_DELAY", -6) },
        { TILE_BONUS_FRUIT, root.GetInt("PELLET_FRUIT_SCORE", 0), root.GetInt("PELLET_FRUIT_MOVEMENT_DELAY", 0) },
    };
    std::string speed = root.GetString("GAME_SPEED_DIFFICULTY", "ORIGINAL");
    m_nStepTime = speed == "EASY" ? 150 : speed == "NORMAL" ? 134 : 108;
    m_nTimeScale = speed == "EASY" ? 334 : speed == "NORMAL" ? 300 : 269;
    m_nChangeScale = speed == "EASY" || speed == "NORMAL" ? 20 : 16;
    m_GhostScores = {root.GetInt("GHOST_EATEN_SCORE_FIRST", 200), root.GetInt("GHOST_EATEN_SCORE_SECOND", 400),
                     root.GetInt("GHOST_EATEN_SCORE_THIRD", 800), root.GetInt("GHOST_EATEN_SCORE_FOURTH", 1600)};
    m_nLives = root.GetInt("START_NUMBER_OF_LIVES", 3);
    m_nExtraLifeScore = root.GetInt("BONUS_LIFE_MIN_SCORE", 10000);
    m_bMoreExtraLives = root.GetBool("ADD_EXTRA_LIFE_ON_EVERY_MULTIPLE", false);
    std::vector<Fruit> random;
    const JSONValue *randomList = root.GetItem("GLOBAL_FRUIT_ARRAY_RANDOM");
    if (randomList != nullptr) {
        for (const auto &item : randomList->m_Items)
            random.push_back({ String(item.second.GetString("FRUIT_NAME", "ID1_CHERRIES").c_str()), item.second.GetInt("FRUIT_SCORE", 100) });
    }
    const Stage forAll = {
        root.GetInt("GLOBAL_DIFFICULTY_FROM_STAGE_0_TO_20", 20),
        root.GetInt("GLOBAL_REMAINING_PELLETS_FIRST_DIFF_FLAG", 120),
        root.GetInt("GLOBAL_REMAINING_PELLETS_SECOND_DIFF_FLAG", 40),
        root.GetInt("GLOBAL_EATEN_PELLETS_AFTER_DEAD_SET_PINK_EXITING_HOME", 7),
        root.GetInt("GLOBAL_EATEN_PELLETS_AFTER_DEAD_SET_BLUE_GOING_TO_CENTER_OF_HOME", 17),
        root.GetInt("GLOBAL_EATEN_PELLETS_AFTER_DEAD_RESET_EASIER_FLAG", 32),
        root.GetBool("GLOBAL_REST_MODE", true),
        0,
        { { String(root.GetString("GLOBAL_FRUIT_NAME", "ID1_CHERRIES").c_str()), root.GetInt("GLOBAL_FRUIT_SCORE", 100) } },
        ReadValues(root.GetItem("GLOBAL_FRUIT_SHOW_AFTER_X_EATEN_PELLETS"), { 70, 170 }),
        root.GetBool("GLOBAL_FRUIT_FROM_NEST", false),
    };
    m_bSmoothTiles = root.GetString("GLOBAL_TILESET_MODE", "CLASSIC") == "SMOOTH";
    m_nLoopStart = root.GetInt("MAZE_PER_STAGE_LOOP_FROM_ID", 0);
    const JSONValue *stages = root.GetItem("MAZE_PER_STAGE");
    const JSONValue *specials = root.GetItem("SPECIAL_STAGES_MAZES");
    if (stages == nullptr || stages->m_Items.empty()) {
        SetDefaultStageInfos();
    } else {
        m_Mazes.clear();
        m_Stages.clear();
        m_SpecialStages.clear();
        for (const auto &stage : stages->m_Items) {
            m_Mazes.push_back(String(stage.second.GetString("NAME", FIRST_MAZE).c_str()));
            m_Stages.push_back(ReadStage(stage.second, forAll, random));
        }
        m_nStageMazes = (int)m_Mazes.size();
        if (specials != nullptr) {
            for (const auto &stage : specials->m_Items) {
                SpecialStage special = { stage.second.GetInt("MAZE_STAGE_NUMBER", -1), (int)m_Mazes.size() };
                m_Mazes.push_back(String(stage.second.GetString("NAME", FIRST_MAZE).c_str()));
                m_Stages.push_back(ReadStage(stage.second, forAll, random));
                if (0 <= special.m_nStage)
                    m_SpecialStages.push_back(special);
            }
        }
    }
    if (m_nStageMazes - 1 < m_nLoopStart)
        m_nLoopStart = m_nStageMazes - 1;
}

// 0x2c89d8: the maze of a stage, from 0. After the last one they go round from m_nLoopStart. The first stage's special maze
// is a hidden one, only shown when the window's m_bHiddenFirstMaze is set.
int CProgressData::GetStageID(int stage)
{
    for (const SpecialStage &special : m_SpecialStages) {
        if (special.m_nStage - 1 == stage && (stage != 0 || PacManTEWindow::GetInstance()->m_bHiddenFirstMaze))
            return special.m_nMaze;
    }
    int looped = m_nStageMazes - m_nLoopStart;
    return stage < m_nLoopStart ? stage : m_nLoopStart + (stage - m_nLoopStart) % looped;
}

// 0x32bbc0. (New: the player's own mazes.)
String CProgressData::GetMazeName(int stage)
{
    std::string name;
    if (ModFolder::GetMazeName(stage, name))
        return String(name.c_str());
    return m_Mazes[(size_t)GetStageID(stage)];
}

// no function of its own in the game: what can be eaten
bool CProgressData::IsPellet(unsigned char tile)
{
    return tile == TILE_PELLET || tile == TILE_POWER_PELLET || tile == TILE_FAT_PELLET || tile == TILE_FAST_PELLET ||
           tile == TILE_BONUS_FRUIT;
}

// no function of its own in the game
const CProgressData::Stage &CProgressData::GetStage(int stage)
{
    return m_Stages[(size_t)GetStageID(stage)];
}

// no function of its own in the game: null for what is no pellet
const CProgressData::Pellet *CProgressData::GetPellet(unsigned char tile)
{
    for (const Pellet &pellet : m_Pellets) {
        if (pellet.m_nTile == tile)
            return &pellet;
    }
    return nullptr;
}
