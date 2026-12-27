// New, not in the game: see Effects.h.
#include "Mods/Effects.h"
#include "Game/CBridge.h"
#include "Game/PacManTEWindow.h"
#include "Mods/ModFolder.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Text/TextRenderer.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Rendering::VertexFormat;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;

enum { MAZE_COLUMNS = 28, MAZE_ROWS = 31 };

static const float TURN = 6.2831853f;

Effects::View Effects::m_View;
float Effects::m_fSpeed = 1.0f;
int Effects::m_eControls;
bool Effects::m_bHidden[PARTS];
int Effects::m_nRealTime;
float Effects::m_fTimeLeft;
std::string Effects::m_sDisguises[CHARACTERS];
std::string Effects::m_sText;
int Effects::m_nTextTime;
int Effects::m_nEchoTime;
ImageData *Effects::m_pPicture;
ImageData *Effects::m_pLast;
int Effects::m_nPictureWidth;
int Effects::m_nPictureHeight;
bool Effects::m_bLastKnown;

Effects::View::View()
    : m_fAngle(0.0f), m_fZoom(1.0f), m_fWave(0.0f), m_fTwist(0.0f), m_fPhase(0.0f), m_fColors(0.0f), m_fEcho(0.0f), m_fStretchX(1.0f),
      m_fStretchY(1.0f), m_nCopies(1)
{
}

bool Effects::View::IsUsual() const
{
    return m_fAngle == 0.0f && m_fZoom == 1.0f && m_fWave == 0.0f && m_fTwist == 0.0f && m_fColors == 0.0f && m_fEcho == 0.0f &&
           m_fStretchX == 1.0f && m_fStretchY == 1.0f && m_nCopies == 1;
}

void Effects::Reset()
{
    m_View = View();
    m_fSpeed = 1.0f;
    m_fTimeLeft = 0.0f;
    m_eControls = CONTROLS_NORMAL;
    for (std::string &disguise : m_sDisguises)
        disguise.clear();
    for (bool &hidden : m_bHidden)
        hidden = false;
    m_nTextTime = 0;
    m_bLastKnown = false;
}

// ---------------------------------------------------------------- time and keys

int Effects::GetGameTime(int ticks)
{
    if (!ModFolder::IsInUse() || m_fSpeed == 1.0f)
        return ticks;
    float time = (float)ticks * m_fSpeed + m_fTimeLeft;
    m_fTimeLeft = time - std::floor(time);
    return (int)time;
}

unsigned int Effects::GetKey(unsigned int key)
{
    for (int direction = 0; direction < 4 && ModFolder::IsInUse(); direction++) {
        if (key == CBridge::DIRECTION_KEYS[direction])
            return CBridge::DIRECTION_KEYS[(direction + m_eControls) % 4];
    }
    return key;
}

bool Effects::IsHidden(int part)
{
    return m_bHidden[part] && ModFolder::IsInUse();
}

void Effects::Update(int ticks)
{
    m_nRealTime = ticks;
    m_nTextTime = std::max(0, m_nTextTime - ticks);
    m_nEchoTime = m_nEchoTime + ticks;
}

// ---------------------------------------------------------------- how the characters look

static const struct { const char *name, *picture; } LOOKS[] = {
    { "player", "PAC_" }, { "blinky", "BLINKY_" }, { "pinky", "PINKY_" }, { "inky", "INKY_" }, { "clyde", "CLYDE_" }, { "eyes", "EYES_" },
    { "cherries", "ID1_CHERRIES" }, { "strawberry", "ID2_STRAWBERRY" }, { "peach", "ID3_PEACH" }, { "apple", "ID4_APPLE" },
    { "pretzel", "ID6_PRETZEL" }, { "pear", "ID7_PEAR" }, { "banana", "ID8_BANANA" },
};

bool Effects::SetDisguise(int character, const char *as)
{
    if (as == nullptr) {
        m_sDisguises[character].clear();
        return true;
    }
    for (const auto &look : LOOKS) {
        if (strcmp(look.name, as) == 0) {
            m_sDisguises[character] = look.picture;
            return true;
        }
    }
    return false;
}

bool Effects::DrawDisguise(int character, int direction, int frame, int x, int y)
{
    static const char *const directions[] = { "RIGHT", "DOWN", "LEFT", "UP" };
    const std::string &picture = m_sDisguises[character];
    if (picture.empty() || !ModFolder::IsInUse())
        return false;
    CBridge *bridge = CBridge::GetInstance();
    if (picture.compare(0, 2, "ID") == 0) {
        bridge->m_pFruits->PaintFrame(bridge->m_pFruits->GetFrameByName(picture.c_str()), x, y, 0);
        return true;
    }
    bool eyes = picture == "EYES_";     // one picture for each direction; the monsters have two, and she has four
    int first = bridge->m_pObjects->GetFrameByName((picture + directions[direction & 3] + (eyes ? "" : "_1")).c_str());
    bridge->m_pObjects->PaintFrame(first + (eyes ? 0 : frame % (picture == "PAC_" ? 4 : 2)), x, y, 0);
    return true;
}

// ---------------------------------------------------------------- the picture

void Effects::ShowText(const char *text, int time)
{
    m_sText = text;
    m_nTextTime = time;
}

// over the middle of the maze, and bent with it
void Effects::DrawText()
{
    CBridge *bridge = CBridge::GetInstance();
    Font *font = PacManTEWindow::GetInstance()->GetPooledResourceFont(ResourcesPool::FONT_LARGE);
    if (font == nullptr || m_nTextTime <= 0)
        return;
    enum { CENTERED_LINES = 0x40002 };      // as the hint about swipes has it
    int size = bridge->m_nTileSize;
    nwRectT<int> room(bridge->m_nMazeX + size * 2, bridge->m_nMazeY + size * 17, size * 24, size * 6);
    TextRenderer text(font, 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    int shadow = std::max(1, size / 8);
    text.m_Color = Color(Color::BLACK);
    text.DrawString(String(m_sText.c_str()), nwRectT<int>(room.left + shadow, room.top + shadow, size * 24, size * 6), CENTERED_LINES, nullptr);
    text.m_Color = Color(Color::WHITE);
    text.DrawString(String(m_sText.c_str()), room, CENTERED_LINES, nullptr);
}

void Effects::ForgetPictures(Renderer *renderer)
{
    for (ImageData **picture : { &m_pPicture, &m_pLast }) {
        if (*picture != nullptr)
            renderer->DestroyTexture(*picture);
        delete *picture;
        *picture = nullptr;
    }
    m_bLastKnown = false;
}

// a point of the maze's picture, from -1 to 1 in both directions, where it is seen
static void Bend(const Effects::View &view, float &x, float &y)
{
    enum { WAVES = 2 };
    x = x * view.m_fStretchX;
    y = y * view.m_fStretchY;
    float waveX = std::sin((y * WAVES + view.m_fPhase * 3.0f) * TURN * 0.5f) * view.m_fWave * 0.15f;
    float waveY = std::sin((x * WAVES + view.m_fPhase * 2.0f) * TURN * 0.5f) * view.m_fWave * 0.15f;
    x = x + waveX;
    y = y + waveY;
    float distance = std::min(1.0f, std::sqrt(x * x + y * y));
    float angle = (view.m_fAngle + view.m_fTwist * (1.0f - distance)) * TURN / 360.0f;
    float turnedX = x * std::cos(angle) - y * std::sin(angle);
    y = (x * std::sin(angle) + y * std::cos(angle)) * view.m_fZoom;
    x = turnedX * view.m_fZoom;
}

// one of the three parts of a colour of the rainbow
static float GetRainbow(float place, int part)
{
    return 0.6f + 0.4f * std::cos((place + (float)part / 3.0f) * TURN);
}

void Effects::DrawPicture(Renderer *renderer, ImageData *picture, const View &view, float alpha)
{
    enum { CELLS = 24 };
    CBridge *bridge = CBridge::GetInstance();
    float width = (float)m_nPictureWidth;
    float height = (float)m_nPictureHeight;
    const int unit = 0;
    renderer->SetTexture(unit, picture);
    renderer->SetRasterPrimitivesType(NamcoWorks::System::Rendering::PRIMITIVE_TRIANGLES);
    static std::vector<unsigned short> indices;     // two triangles for each cell
    if (indices.empty()) {
        for (int row = 0; row < CELLS; row++) {
            for (int column = 0; column < CELLS; column++) {
                int corner = row * (CELLS + 1) + column;
                for (int index : { corner, corner + CELLS + 1, corner + 1, corner + CELLS + 1, corner + CELLS + 2, corner + 1 })
                    indices.push_back((unsigned short)index);
            }
        }
    }
    std::vector<VertexFormat::VT_V2FC4BT2F> points((CELLS + 1) * (CELLS + 1));
    int copies = view.m_nCopies;
    for (int copy = 0; copy < copies * copies; copy++) {
        int copyX = copy % copies;
        int copyY = copy / copies;
        for (int i = 0; i < (int)points.size(); i++) {
            VertexFormat::VT_V2FC4BT2F &point = points[(size_t)i];
            float across = (float)(i % (CELLS + 1)) / (float)CELLS;
            float down = (float)(i / (CELLS + 1)) / (float)CELLS;
            float x = (across * 2.0f - 1.0f) * (copyX % 2 == 0 ? 1.0f : -1.0f);
            float y = (down * 2.0f - 1.0f) * (copyY % 2 == 0 ? 1.0f : -1.0f);
            // all copies together are bent as one picture
            x = ((x + 1.0f) / 2.0f + (float)copyX) / (float)copies * 2.0f - 1.0f;
            y = ((y + 1.0f) / 2.0f + (float)copyY) / (float)copies * 2.0f - 1.0f;
            Bend(view, x, y);
            point.x = (float)bridge->m_nMazeX + (x + 1.0f) / 2.0f * width;
            point.y = (float)bridge->m_nMazeY + (y + 1.0f) / 2.0f * height;
            point.u = across * width / (float)picture->m_nTextureWidth;
            point.v = (1.0f - down) * height / (float)picture->m_nTextureHeight;
            for (int part = 0; part < 3; part++)
                point.color[part] = (unsigned char)(255.0f * (1.0f + (GetRainbow(across * 0.5f + down * 0.5f + view.m_fPhase, part) - 1.0f) * view.m_fColors));
            point.color[3] = (unsigned char)(255.0f * alpha);
        }
        int pointCount = (int)points.size();
        int indexCount = (int)indices.size();
        renderer->UploadRasterPoints(points.data(), pointCount, indices.data(), indexCount);
        renderer->Fence();
    }
}

// after the maze, its characters and texts were drawn
void Effects::Paint(Renderer *renderer)
{
    if (!ModFolder::IsInUse())
        return;
    DrawText();
    if (m_View.IsUsual()) {
        m_bLastKnown = false;
        return;
    }
    enum { ECHO_TIME = 16 };
    CBridge *bridge = CBridge::GetInstance();
    int width = bridge->m_nTileSize * MAZE_COLUMNS;
    int height = bridge->m_nTileSize * MAZE_ROWS;
    if (width != m_nPictureWidth || height != m_nPictureHeight)
        ForgetPictures(renderer);
    m_nPictureWidth = width;
    m_nPictureHeight = height;
    auto take = [&](ImageData *&picture) {
        renderer->Fence();
        renderer->CopyPixelsToTexture(bridge->m_nMazeX, bridge->m_nMazeY, width, height, picture);
    };
    take(m_pPicture);
    renderer->PushClipState();
    renderer->SetClip(bridge->m_nMazeX, bridge->m_nMazeY, width, height, false);
    renderer->PushColor();
    renderer->SetColor(Color(Color::BLACK));
    renderer->FillRect(bridge->m_nMazeX, bridge->m_nMazeY, width, height);
    renderer->PopColor();
    bool echo = 0.0f < m_View.m_fEcho && m_bLastKnown;
    if (echo) {     // a little larger each time, so that it flows outwards
        View larger;
        larger.m_fZoom = 1.02f;
        DrawPicture(renderer, m_pLast, larger, 1.0f);
    }
    DrawPicture(renderer, m_pPicture, m_View, echo ? 1.0f - m_View.m_fEcho : 1.0f);
    renderer->PopClipState();
    if (0.0f < m_View.m_fEcho && (!m_bLastKnown || ECHO_TIME <= m_nEchoTime)) {
        take(m_pLast);
        m_bLastKnown = true;
        m_nEchoTime = 0;
    }
}
