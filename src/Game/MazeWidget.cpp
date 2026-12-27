// MazeWidget, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/MazeWidget.h"
#include "Game/Camera.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include <algorithm>
#include <cstring>

using NamcoWorks::Grin::Appearance;
using NamcoWorks::Grin::Desktop;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::RenderContext;
using NamcoWorks::System::Rendering::Renderer;

ClassDesc *MazeWidget::CD;

// 0x3b1a80
MazeWidget::MazeWidget() : Widget("Widget"), m_pMaze(nullptr), m_ePhase(MAZE_NORMAL), m_pTiles(nullptr)
{
    SetReceiveInput(false);
}

// 0x3b49b0: a copy of the tileset's image, the size of the maze. (The game's can also be made smaller, for lists.)
MazeWidget::MazeWidget(Maze *maze, MazeBlinkPhase phase) : Widget("Widget"), m_pMaze(maze), m_ePhase(phase), m_pTiles(new ImageData())
{
    SetReceiveInput(false);
    // new: of a large maze only as much as is seen
    SetSize(std::min((int)Camera::COLUMNS, maze->m_nWidth) * maze->m_Tileset.m_nTileSize,
            std::min((int)Camera::ROWS, maze->m_nHeight) * maze->m_Tileset.m_nTileSize);
    ImageData *image = maze->m_Tileset.m_pSprite->m_pImage;
    m_pTiles->m_iWidth = (int)image->m_iWidth;
    m_pTiles->m_iHeight = (int)image->m_iHeight;
    m_pTiles->m_nTextureWidth = image->m_nTextureWidth;
    m_pTiles->m_nTextureHeight = image->m_nTextureHeight;
    size_t size = (size_t)((int)image->m_iWidth * (int)image->m_iHeight * 4);
    m_pTiles->m_pPixels = new unsigned char[size];
    ReplaceColors();
    if (Renderer::m_pKernelModuleInst != nullptr)
        Renderer::m_pKernelModuleInst->CreateTexture(m_pTiles);
}

// 0x3b0888
MazeWidget::~MazeWidget()
{
    if (Renderer::m_pKernelModuleInst != nullptr && m_pTiles != nullptr)
        Renderer::m_pKernelModuleInst->DestroyTexture(m_pTiles);
    delete m_pTiles;
}

// 0x3b1af8
void *MazeWidget::InstantiateClass()
{
    return new MazeWidget();
}

// 0x2b385c
ClassDesc *MazeWidget::GetCD()
{
    return CD;
}

// 0x364a64
bool MazeWidget::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355ac8
bool MazeWidget::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x30e22c: only pixels that have exactly one of the colours
void MazeWidget::ReplaceColors()
{
    ImageData *image = m_pMaze->m_Tileset.m_pSprite->m_pImage;
    memcpy(m_pTiles->m_pPixels, image->m_pPixels, (size_t)((int)image->m_iWidth * (int)image->m_iHeight * 4));
    unsigned char *end = m_pTiles->m_pPixels + (int)m_pTiles->m_iWidth * (int)m_pTiles->m_iHeight * 4;
    for (unsigned char *pixel = m_pTiles->m_pPixels; pixel < end; pixel += 4) {
        for (const Tileset::ReplacePair &pair : m_pMaze->m_Tileset.m_Colors[m_ePhase]) {
            if (memcmp(pixel, &pair.m_Original, 4) == 0) {
                memcpy(pixel, &pair.m_Replacement, 4);
                break;
            }
        }
    }
    m_pTiles->MarkAsChanged();
}

// 0x40e134: the sprite with this widget's image in place of its own
void MazeWidget::OnPaint(Renderer *renderer, Appearance *)
{
    if (m_pMaze == nullptr)
        return;
    MomongaSprite *sprite = m_pMaze->m_Tileset.m_pSprite;
    ImageData *image = sprite->m_pImage;
    sprite->m_pImage = m_pTiles;
    renderer->EnableStencil(false);
    int cameraX, cameraY;
    Camera::GetOffset(cameraX, cameraY);
    m_pMaze->Render(renderer, cameraX, cameraY, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    sprite->m_pImage = image;
}

// 0x2f9dc8: after the textures were lost, before the picture is drawn into its texture again
bool MazeWidget::PrepareWidgetForRenderToTexture(bool prepare)
{
    if (prepare && m_pTiles != nullptr) {
        m_pTiles->ClearTexDataWithoutTextureDestroy();
        if (Renderer::m_pKernelModuleInst != nullptr)
            Renderer::m_pKernelModuleInst->CreateTexture(m_pTiles);
    }
    return prepare;
}

// 0x410a78. (New: when the driver cannot draw into a texture, or the maze scrolls, the picture is drawn in every frame instead.)
void MazeWidget::Precache()
{
    if (Renderer::m_pKernelModuleInst == nullptr)
        return;
    Show(true);
    if (Camera::IsNeeded())
        return;
    Desktop::m_pInstance->PrerenderItem(this, Renderer::m_pKernelModuleInst, true);
    if (!RenderContext::m_bOffscreenWorks)
        DrawInEveryFrame();
}

void MazeWidget::DrawInEveryFrame()
{
    if (Renderer::m_pKernelModuleInst == nullptr || m_pPrerendered == nullptr)
        return;
    Desktop::m_pInstance->RemovePrerenderedItem(this);
    Renderer::m_pKernelModuleInst->DestroyTexture(m_pPrerendered);
    delete m_pPrerendered;
    m_pPrerendered = nullptr;
}

// 0x40cf0c: two cells of the door, or of road
void MazeWidget::DrawNestDoor(int x, int y, bool closed)
{
    MomongaSprite *sprite = m_pMaze->m_Tileset.m_pSprite;
    ImageData *image = sprite->m_pImage;
    sprite->m_pImage = m_pTiles;
    int animation = sprite->GetAnimationByName(closed ? "nest_door" : "road");
    int frame = sprite->GetAnimFrameFromTick(animation, 0);
    sprite->PaintAnimFrame(animation, frame, x, y, 0);
    sprite->PaintAnimFrame(animation, frame, x + m_pMaze->m_Tileset.m_nTileSize, y, 0);
    sprite->m_pImage = image;
}
