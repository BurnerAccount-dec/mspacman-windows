// What the programs that check the game have in common: frames, and playing it without a player.
#pragma once
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/CStageData.h"
#include "Game/SoundLoader.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include <cstdio>
#include <vector>

// a frame of 16 ms, whatever the clock says
static void Frame()
{
    NamcoWorks::System::Kernel::Root::ResumeOneFrame();
    NamcoWorks::System::Kernel::Root::Tick();
}

static int failures = 0;

static void check(bool ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        failures++;
}

static bool alone = true;       // without monsters and fruits

// the page's game goes on for a time, by frames of 1/60 of a second
static void Play(int milliseconds)
{
    for (int time = 0; time < milliseconds; time += 16) {
        if (alone) {
            CStageData::GetInstance()->m_nGhosts = 0;
            CBridge::GetInstance()->m_Settings.m_uFruitsShown = ~0u;
        }
        SoundLoader::GetInstance()->PreUpdate(16);
        CBridge::GetInstance()->OnUpdate(16);
        SoundLoader::GetInstance()->PostUpdate();
    }
}

// the first turn on the shortest way from a cell of the map to a pellet, by the tunnels too; -1 for no pellet left
static int WayToPellet(CMaze &maze, int start)
{
    std::vector<int> way((size_t)CMaze::GetMapSize(), -1);
    std::vector<int> next(1, start);
    for (size_t i = 0; i < next.size(); i++) {
        CMaze::Point tile = CMaze::VRAM2TilePos(next[i]);
        for (int direction = 0; direction < 4; direction++) {
            static const int steps[4][2] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
            int index = CMaze::TilePos2VRAM(tile.x + steps[direction][0], tile.y + steps[direction][1]);
            if (index == start || way[(size_t)index] != -1 || maze.m_pSettings->m_Vram[index] == CProgressData::TILE_WALL)
                continue;
            way[(size_t)index] = i == 0 ? direction : way[(size_t)next[i]];
            if (CProgressData::IsPellet(maze.m_pSettings->m_Vram[index]))
                return way[(size_t)index];
            next.push_back(index);
        }
    }
    return -1;
}

// on the shortest way to the nearest pellet
static void Steer(CGameSettings &game, CMaze &maze)
{
    static const int keys[4] = {CBridge::KEY_RIGHT, CBridge::KEY_DOWN, CBridge::KEY_LEFT, CBridge::KEY_UP};
    int way = WayToPellet(maze, game.m_Puckman.m_nIndex);
    if (way != -1)
        CBridge::GetInstance()->m_uKeys = (unsigned int)keys[way];      // whatever scripts make of the keys
}

// a stage is played by steering her to the nearest pellet, time and again. False when it takes over ten minutes.
static bool EatAll(CGameSettings &game, CMaze &maze)
{
    for (int frame = 0; frame < 36000 && game.m_nState == CGameLoop::STATE_PLAYING; frame++) {
        Steer(game, maze);
        Play(16);
        if (maze.m_pSettings->m_Vram[game.m_Puckman.m_nIndex] == CProgressData::TILE_WALL)
            return false;
    }
    return game.m_nPelletsEaten == game.m_nPellets;
}
