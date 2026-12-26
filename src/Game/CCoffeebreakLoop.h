// CCoffeebreakLoop (libfmk.so, arm64): the scenes between some stages: "They meet", "The chase" and "Junior". Each is a row of
// steps; in each step some actors move, at a steady speed.
#pragma once
#include <vector>

namespace NamcoWorks { namespace System { namespace Rendering { class Renderer; } } }

class CCoffeebreakLoop
{
public:
    enum { SCENES = 3 };

    CCoffeebreakLoop();
    void Init(int scene);
    void FrameProc(int ticks);
    void Paint(NamcoWorks::System::Rendering::Renderer *renderer);
    void Skip();
    void Stop() { m_bPlaying = false; }
    bool IsPlaying() const { return m_bPlaying; }
    int GetScene() const { return m_nScene; }

private:
    enum { ACTOR_PAC, ACTOR_MSPAC, ACTOR_INKY, ACTOR_PINKY, ACTOR_HEART, ACTOR_CLAPBOARD, ACTOR_TEXT, ACTOR_STORK, ACTOR_BABY, ACTOR_NUMBER, ACTORS };
    enum { AS_BEFORE = -12345 };

    // what an actor does in a step. A value can stay as it was in the step before.
    struct Move
    {
        int m_nActor;
        const char *m_szImage;      // the first of its pictures
        int m_nImages;              // shown in turn
        int m_nX, m_nY;             // where it starts
        int m_nTimeX, m_nTimeY;     // how long it takes for a pixel, below 0 for going left or up; 0 to stand still
    };

    struct Step
    {
        int m_nTime;
        std::vector<Move> m_Moves;
    };

    // an actor on the screen
    struct Actor
    {
        int m_nX, m_nY;             // 0x0c, 0x10
        int m_nWaitX, m_nWaitY;     // 0x14, 0x18: the time that is not used up by a pixel yet
        int m_nTimeX, m_nTimeY;     // 0x1c, 0x20
    };

    bool m_bPlaying;
    int m_nScene;           // 0x10
    int m_nStep;            // 0x20
    int m_nStepTime;        // 0x24
    int m_nEndTime;         // 0x28: how long the music may go on after the last step
    int m_nImageTime;       // 0x2c
    int m_nImage;           // 0x30: which of their pictures the actors show
    int m_nSize;            // of the characters' pictures
    std::vector<Step> m_Steps;
    Actor m_Actors[ACTORS];

    void InitScene();
    void AddClapboard(const char *number, const char *text, int left, int top);
    void InitStep();
    void MoveActors(int time);
    static int GetSpeed(int time, int distance);
    static int MovePixels(int &wait, int timeForOne);
};
