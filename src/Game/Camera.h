// New, not in the game: which part of a maze is seen when it is larger than the 28x31 cells that there is room for. It follows her
// a little late, and stops at once where the maze ends. In a maze of the usual size it does nothing.
#pragma once

struct CGameSettings;

class Camera
{
public:
    enum { COLUMNS = 28, ROWS = 31 };       // that are seen

    static void Update(const CGameSettings &game, int ticks);
    static void GoToPlayer(const CGameSettings &game);          // at once
    static void LookAt(float column, float row);                // the middle of the view, from 0, instead of her
    static void FollowPlayer();
    static void GetOffset(int &x, int &y);                      // of the view in the maze, in pixels
    static bool IsSeen(int x, int y, int room);                 // a place on the screen, or something this large around it
    static bool IsCellSeen(int column, int row, float inside);  // from 0; and this many cells away from the view's edge
    static bool IsNeeded();                                     // whether the maze is larger than the view
    static float GetColumn();                                   // the view's first, from 0
    static float GetRow();

    enum { USUAL_TIME = 320, USUAL_STEPS = 8 };
    static int m_nTime;         // how late it is, in milliseconds
    static int m_nSteps;        // that it goes in for each cell: the maze has 8 pixels there; 0 for as smoothly as it can

private:
    static void GetTarget(const CGameSettings &game, float &column, float &row);
    static float GetSeen(float place);
    static float Limit(float place, int seen, int all);

    static float m_fColumn, m_fRow;         // the view's first
    static bool m_bFollows;
    static float m_fLookColumn, m_fLookRow;
};
