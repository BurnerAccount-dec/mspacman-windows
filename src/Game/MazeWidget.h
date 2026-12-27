// MazeWidget (libfmk.so, arm64): a maze's picture, in its colours for one phase, drawn into a texture once.
#pragma once
#include "Game/Maze.h"
#include "NamcoWorks/Grin/Widget.h"

namespace NamcoWorks { namespace System { namespace Importers { class ImageData; } } }

class MazeWidget : public NamcoWorks::Grin::Widget
{
public:
    Maze *m_pMaze;                                          // 0x540: the page's
    MazeBlinkPhase m_ePhase;                                // 0x548
    NamcoWorks::System::Importers::ImageData *m_pTiles;     // 0x550: the tileset's image in the maze's colours

    static NamcoWorks::System::Reflection::ClassDesc *CD;

    MazeWidget();
    MazeWidget(Maze *maze, MazeBlinkPhase phase);
    ~MazeWidget() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    void OnPaint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;
    bool PrepareWidgetForRenderToTexture(bool prepare) override;
    void Precache();
    void DrawInEveryFrame();        // new: from now on; the maze can change then
    void ReplaceColors();
    void DrawNestDoor(int x, int y, bool closed);
};
