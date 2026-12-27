// GamePage (libfmk.so, arm64): the page the game is played on: the stage's maze with the places for the controls around it.
#pragma once
#include "Game/CustomMenuPage.h"

class Maze;
class MazeWidget;

class GamePage : public CustomMenuPage
{
public:
    enum { KIND_NEW, KIND_RESUME, KIND_DEMO };

    int m_eGameType;                            // 0x7c0: the difficulty, 0 easy, 1 normal, 2 original
    MazeWidget *m_pMazeWidget;                  // 0x7d8
    MazeWidget *m_pBlinkMazeWidget;             // 0x7e0: hidden, until the maze is cleared
    Maze *m_pMaze;                              // 0x7e8
    NamcoWorksApi::Types::String m_sMazeName;   // 0x7f0: its file
    bool m_bMazeChanged = false;                // new: by a script; it has to be loaded again for the next stage

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    explicit GamePage(int kind = KIND_NEW);
    ~GamePage() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPageLoaded() override;
    void OnPageUnloaded() override;
    void OnPostPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;
    void DoAction(unsigned int action) override;
    int OnUpdate(long long ticks) override;
    bool OnTouch(TouchOutputEvent *event) override;
    bool OnKeyInput(int key, int character, bool pressed) override;
    bool LoadMaze(int stage);
    void PrepareMazeWidget();
    void ShowChangedMaze(bool colors);      // new: after a script changed it
    static void DoGameResultsImmediateTransition();
    static bool GoOnWithStoredGame();

private:
    int m_nDemoTime;                            // how long the demo has been shown

    void ReturnFromDemo();
    MazeWidget *MakeMazeWidget(int phase);
    void SetGameplayLandscapeBackground();
    void SetGameplayPortraitBackground();
    void AddBigFruit();
    void AddBlackBackground(int left, int right, int bottom);
};
