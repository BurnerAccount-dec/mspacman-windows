// CProgressData (libfmk.so, arm64): the stages of a kind of game, from its progress file: which maze each has,
// its fruit, its difficulty and the scores.
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include <vector>

class CProgressData
{
public:
    // what a cell of the maze holds in the game's own map of it (the first members of 0x88 in the game)
    enum {
        TILE_PELLET = 0x10,
        TILE_POWER_PELLET = 0x14,
        TILE_FAT_PELLET = 0x18,
        TILE_FAST_PELLET = 0x1c,
        TILE_BONUS_FRUIT = 0x20,
        TILE_ROAD = 0xfe,
        TILE_WALL = 0xff
    };

    // a stage with a maze of its own
    struct SpecialStage
    {
        int m_nStage;   // from 1
        int m_nMaze;    // in m_Mazes
    };

    // what eating one does
    struct Pellet
    {
        int m_nTile;    // 0x0: TILE_
        int m_nScore;   // 0x2
        int m_nDelay;   // 0x4: CPuckmanAI's m_nDelay after it
    };

    struct Fruit
    {
        NamcoWorksApi::Types::String m_sName;   // its picture's
        int m_nScore;
    };

    // how the game is in a stage
    struct Stage
    {
        int m_nDifficulty;          // 0x390: 0 to 20
        int m_nFewPellets;          // 0x328: with so many left Blinky is faster
        int m_nFewestPellets;       // 0x358: and faster still
        int m_nPinkyAfterDeath;     // 0x290: the pellets eaten in a new life before each leaves the nest
        int m_nInkyAfterDeath;      // 0x2c0
        int m_nClydeAfterDeath;     // 0x2f0
        bool m_bRestMode;           // 0x3c0: whether the monsters rest at times
        int m_nScene;               // 0x490: the one after it, from 1; 0 for none
        std::vector<Fruit> m_Fruits;            // 0x520, 0x550: one of them comes
        std::vector<int> m_FruitShownAfter;     // 0x5e0: this many pellets, each time
        bool m_bFruitFromNest;                  // new: it appears above the nest and looks for a power pellet, see CFruitAI
    };

    int m_nLoopStart;                                       // 0x00: the maze that follows the last one
    std::vector<NamcoWorksApi::Types::String> m_Mazes;      // 0x08: their files; the special stages' are after the others
    int m_nStageMazes;                                      // 0x38: how many are not special
    std::vector<SpecialStage> m_SpecialStages;              // 0x40
    int m_nStages;                                          // 0x70: the game is won after the last; -1 for no last one
    std::vector<Pellet> m_Pellets;                          // 0x88
    std::vector<int> m_GhostScores;                         // 0xb8: for the first one caught to the fourth
    int m_nLives;                                           // 0xe8: at the start
    bool m_bMoreExtraLives;                                 // 0xe9: one each time the score below is reached again
    int m_nExtraLifeScore;                                  // 0xec
    int m_nChangeScale;                                     // 0xf0: of the monsters' times
    bool m_bSmoothTiles;                                    // 0x158
    int m_nTimeScale;                                       // 0x280
    int m_nStepTime;                                        // 0x284: of a step of the game, a fifth less than it is used for
    std::vector<Stage> m_Stages;                            // as m_Mazes

    static CProgressData *m_pInstance;
    static const char FIRST_MAZE[];

    CProgressData();
    ~CProgressData();
    static CProgressData *GetInstance();
    void SetDefaultStageInfos();
    bool LoadProgressFromFile(const char *fileName, std::string *copy = nullptr);
    void ParseProcessDataFile(const char *text);
    int GetStageID(int stage);
    NamcoWorksApi::Types::String GetMazeName(int stage);
    const Stage &GetStage(int stage);
    const Pellet *GetPellet(unsigned char tile);
    static bool IsPellet(unsigned char tile);
};
