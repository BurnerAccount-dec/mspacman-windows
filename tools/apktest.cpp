// apktest: opens the .apk with the game's ApkManager and reads a few files through it.
// Usage: apktest "Ms. Pac-Man.apk"
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "NamcoWorksApi/Types/StringUTF8.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "zip/zip.h"
#include "Platform/JavaBridge.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Instruments/Profiler.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Importers/DataImporter.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorksApi/Types/Color.h"
#include "NamcoWorksApi/Math/Utils.h"
#include "NamcoWorksApi/Math/Vector2.h"
#include "NamcoWorksApi/Math/Matrix.h"
#include "NamcoWorksApi/Math/Quaternion.h"
#include "NamcoWorksApi/Math/Transform.h"
#include "NamcoWorksApi/Math/Ray.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "GLRecorder.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorksApi/Types/Unicode.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "TextLayoutCheck.h"
#include "GrinTreeCheck.h"
#include "WidgetCheck.h"
#include "LayersCheck.h"
#include "DesktopCheck.h"
#include "StandardCheck.h"
#include "RichTextCheck.h"
#include "PageCheck.h"
#include "NamcoWorksApi/Types/HashMap.h"
#include <algorithm>
#include <vector>
#include <cmath>
#include <string>
#include <cstdlib>
#include <cstring>
#include <cstdio>

using NamcoWorksApi::Streams::ApkManager;
using NamcoWorksApi::Types::String;

static int failures = 0;

// A process for the kernel test: two properties under a category, counts its ticks and the signal 5 it receives
class TestProcess : public NamcoWorks::System::Kernel::KernelProcess
{
public:
    static NamcoWorks::System::Reflection::ClassDesc *CD;
    NamcoWorks::System::Reflection::nw_property_string m_sTitle;
    NamcoWorks::System::Reflection::nw_property_string m_sLevel;
    int m_iTicks = 0;
    int m_iSignals = 0;
    int m_iChanges = 0;

    TestProcess()
    {
        AddCategory("Game");
        AddProperty("Title", "m_sTitle", &m_sTitle);
        AddProperty("Level", "m_sLevel", &m_sLevel);
    }
    static void *InstantiateClass() { return new TestProcess(); }
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override { return CD; }
    int Start() override { return 0; }
    int Stop() override { return 7; }
    int OnTick(long long ticks) override
    {
        m_iTicks++;
        int signal = 5;
        if (ReceivedKernelSignal(signal))
            m_iSignals++;
        return KernelProcess::OnTick(ticks);
    }
    void OnPropertyChanged(NamcoWorks::System::Reflection::nw_property *) override { m_iChanges++; }
};
NamcoWorks::System::Reflection::ClassDesc *TestProcess::CD;

static void check(bool ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        failures++;
}

// A renderer with no backend, to check the drawing state and the raster batching
class TestRenderer : public NamcoWorks::System::Rendering::Renderer
{
public:
    int m_nTexturesMade = 0;
    void BeginFrame() override {}
    void Clear() override {}
    void Clear(int, int, int) override {}
    unsigned int CreateTexture(NamcoWorks::System::Importers::ImageData *) override { m_nTexturesMade++; return 0; }
    void DestroyTexture(NamcoWorks::System::Importers::ImageData *) override {}
    void SetTexture(const int &unit, NamcoWorks::System::Importers::ImageData *image) override { m_pTextures[unit] = image; }
    void DrawLine(const NamcoWorksApi::Math::Vector3 &, const NamcoWorksApi::Math::Vector3 &) override {}
};

// A sprite's modules, frames and animations as text, the format the emulator comparison uses
static std::string DumpSprite(NamcoWorks::System::Importers::Momonga::MomongaSprite *m, int *hyperframes)
{
    std::string out;
    char b[64];
    snprintf(b, sizeof b, "modules %d\n", m->m_nModules); out += b;
    for (int i = 0; i < m->m_nModules; i++) {
        snprintf(b, sizeof b, "%d %d %d %d ", m->m_pModuleX[i], m->m_pModuleY[i], m->m_pModuleWidth[i], m->m_pModuleHeight[i]);
        out += b; out += m->m_ppModuleNames ? m->m_ppModuleNames[i] : "-"; out += "\n";
    }
    snprintf(b, sizeof b, "frames %d\n", m->m_nFrames); out += b;
    for (int i = 0; i < m->m_nFrames; i++) {
        snprintf(b, sizeof b, "%d %d %d %d ", m->m_pFrameWidth[i], m->m_pFrameHeight[i], m->m_pFramePosX[i], m->m_pFramePosY[i]);
        out += b; out += m->m_ppFrameNames ? m->m_ppFrameNames[i] : "-";
        int n = m->m_pFrameModuleCount[i];
        snprintf(b, sizeof b, " %d:", n); out += b;
        for (int j = 0; j < n; j++) {
            snprintf(b, sizeof b, " %d,%d,%d,%d", m->m_ppFrameModules[i][j], m->m_ppFrameModuleX[i][j], m->m_ppFrameModuleY[i][j],
                     m->m_ppFrameModuleFlags[i][j]);
            out += b;
            if (m->m_ppFrameModuleFlags[i][j] & 4)
                (*hyperframes)++;
        }
        out += "\n";
    }
    snprintf(b, sizeof b, "anims %d\n", m->m_nAnims); out += b;
    for (int i = 0; i < m->m_nAnims; i++) {
        out += m->m_ppAnimNames ? m->m_ppAnimNames[i] : "-";
        int n = m->m_pAnimLength[i];
        snprintf(b, sizeof b, " %d:", n); out += b;
        for (int j = 0; j < n; j++) {
            snprintf(b, sizeof b, " %d,%d,%d,%d,%d", m->m_ppAnimFrames[i][j], m->m_ppAnimFrameX[i][j], m->m_ppAnimFrameY[i][j],
                     m->m_ppAnimFrameTime[i][j], m->m_ppAnimFrameFlags[i][j]);
            out += b;
        }
        out += "\n";
    }
    return out;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("Usage: apktest \"Ms. Pac-Man.apk\"\n");
        return 2;
    }

    String id("main menu-title 2");
    id.FormatID();
    check(id == "ID_MAIN_MENU_TITLE_2", "String::FormatID");
    check(String("0x1F").ToInt() == 31 && String("42").ToInt() == 42, "String::ToInt");
    check(String("abc").EqualsNC("ABC") && !String("").EqualsNC("a"), "String::EqualsNC");
    check(String("a/b/c.png").RFind("/", -1) == 3, "String::RFind");
    check(NamcoWorks::System::IO::Paths::GetLocation("assets/generic/x.png") == "assets/generic", "Paths::GetLocation");

    {
        using NamcoWorksApi::Types::StringUTF8;
        StringUTF8 text("Ms. PAC-MAN \xc3\xa9");
        check(text.Length() == 13 && text[12] == 0xC3A9 && String(text.c_str()) == "Ms. PAC-MAN \xc3\xa9", "StringUTF8: packed UTF-8 characters, c_str");
        StringUTF8 joined = StringUTF8("PAC") + StringUTF8("-MAN");
        check(String(joined.c_str()) == "PAC-MAN" && joined.Find("MAN") == 4 && joined.Find('-') == 3, "StringUTF8: operator+, Find");
        StringUTF8 edited("abcdef");
        edited.Delete(1, 2);
        edited.Insert(1, "XY");
        check(String(edited.c_str()) == "aXYdef", "StringUTF8: Delete, Insert");
        StringUTF8 id("high score-list");
        id.FormatID();
        check(String(id.c_str()) == "ID_HIGH_SCORE_LIST", "StringUTF8: FormatID");
        StringUTF8 spaced("  ab  ");
        StringUTF8 trimmed = spaced.Trim();
        StringUTF8 unspaced("ab  ");
        StringUTF8 cut = unspaced.Trim();
        check(trimmed.Length() == 3 && trimmed[0] == 'a' && trimmed[1] == 'b' && cut.Length() == 2 && cut[0] == 'b', "StringUTF8: Trim, as the game does it");
        check(StringUTF8("0x1F").ToInt() == 31 && StringUTF8("-7").ToInt() == -7 && StringUTF8("ABC").EqualsNC("abc"), "StringUTF8: ToInt, EqualsNC");
        StringUTF8 removed("a-b-c");
        check(removed.RemoveCharacter('-') == 2 && String(removed.c_str()) == "abc", "StringUTF8: RemoveCharacter");
    }

    {
        NamcoWorksApi::Types::Array<int> numbers;
        int values[] = { 5, 3, 9, 1, 7 };
        for (int value : values)
            numbers.Add(value);
        numbers.Remove(9);
        int at = 1;
        int extra = 4;
        numbers.Insert(at, extra);
        bool order = numbers.Count() == 5 && numbers[0] == 5 && numbers[1] == 4 && numbers[2] == 3 && numbers[4] == 7;
        numbers.Sort([](int &a, int &b) { return a - b; });
        bool sorted = numbers[0] == 1 && numbers[4] == 7 && numbers.m_pSortIndex[0] == 3 && numbers.m_pSortIndex[4] == 4;
        numbers.Pop();
        numbers.Add(8);
        bool reused = numbers.Count() == 5 && numbers.m_Items.size() == 5 && numbers[4] == 8;
        check(order && sorted && reused && numbers.Contains(8) && !numbers.Contains(9), "Array<int>: Add, Remove, Insert, Sort, Pop");
        NamcoWorksApi::Types::Array<NamcoWorksApi::Types::StringUTF8> words;
        words.Add(NamcoWorksApi::Types::StringUTF8("BLINKY"));
        words.Add(NamcoWorksApi::Types::StringUTF8("PINKY"));
        NamcoWorksApi::Types::Array<NamcoWorksApi::Types::StringUTF8> copied(words);
        words.Clear();
        check(words.Count() == 0 && copied.Count() == 2 && String(copied[1].c_str()) == "PINKY", "Array<StringUTF8>: copy, Clear");
    }

    {
        using namespace NamcoWorks::System::Reflection;
        RegisterClasses();
        ClassLibrary *library = ClassLibrary::Instance();
        ClassDesc *window = library->GetClassDesc("PacManTEWindow");
        ClassDesc *page = library->GetClassDesc("CustomMenuPage");
        bool registered = library->m_Classes.Count() == 302 && window != nullptr && window->m_nID == 3 && page != nullptr;
        bool bases = window->m_BaseIDs[0] == (long)library->GetClassDesc("Window")->m_nID && page->m_BaseIDs.Count() == 4;
        bool kinds = library->IsKindOf(window, library->GetClassDesc("Widget")) && library->IsKindOf(page, library->GetClassDesc("SupportsKeyInput"))
            && library->IsKindOf(library->GetClassDesc("MenuMainPage"), library->GetClassDesc("Page"))
            && !library->IsKindOf(window, library->GetClassDesc("Page"));
        // TrueTypeFace names its base "Resources::ResourceData", which no class is called, so it stays unresolved in the game too
        long unresolved = 0;
        for (int i = 0; i < library->m_Classes.Count(); i++)
            for (int j = 0; j < library->m_Classes[i]->m_BaseIDs.Count(); j++)
                if (library->m_Classes[i]->m_BaseIDs[j] < 0 && !library->m_Classes[i]->m_sName.Equals("TrueTypeFace"))
                    unresolved++;
        NamcoWorksApi::Types::Array<ClassDesc *> pages;
        library->FindClasses((char *)"Page", pages);
        printf("      %d classes, %ld unresolved base classes, %d page classes\n", library->m_Classes.Count(), unresolved, pages.Count());
        check(registered && bases && kinds && unresolved == 0 && pages.Count() > 30, "ClassLibrary: 302 classes, IDs, base classes, IsKindOf, FindClasses");
    }

    {
        using namespace NamcoWorks::System;
        using NamcoWorks::System::Kernel::Root;
        Reflection::ClassLibrary *library = Reflection::ClassLibrary::Instance();
        TestProcess::CD = library->CreateClassDesc("TestProcess", TestProcess::InstantiateClass, "KernelProcess", nullptr, nullptr,
                                                   nullptr, nullptr, nullptr, nullptr, false, false);
        Root::Start();
        Root::LoadModules("KrnThreadManager;Profiler;NoSuchModule");
        Root::StartModules();
        bool modules = Root::m_pRunningModules.Count() == 2 && Root::ModuleExists("Profiler") == 1 &&
                       NamcoWorksApi::Threads::KrnThreadManager::KernelModuleInstance() != nullptr &&
                       Instruments::Profiler::m_pKernelModuleInst != nullptr;
        check(modules, "Root: modules loaded by class name");

        int index = Root::LoadProcess("TestProcess", true);
        TestProcess *process = (TestProcess *)Root::m_pRunningProcesses[index];
        bool loaded = index == 0 && Root::GetProcessID(process) == 1 && Root::ProcessExists("TestProcess") == 0 &&
                      process->m_iOwnerProcess == 1 && Root::LoadProcess("NoSuchProcess", true) == -1;
        check(loaded, "Root: process loaded and started, owner process ID");

        // an event belongs to the process that was current when it was made (here 2, left by the failed LoadProcess)
        Root::PostSignal(5);
        Root::DoTick(16);
        int otherProcess = process->m_iSignals;
        Root::m_iCurrentTimeframeProcess = 0;
        Root::PostSignal(5);
        Root::DoTick(16);
        int afterFirst = process->m_iSignals;
        Root::DoTick(16);
        check(process->m_iTicks == 3 && otherProcess == 0 && afterFirst == 1 && process->m_iSignals == 1,
              "EventDispatcher: events of other processes skipped, read on the next frame only");

        Reflection::nwObject *object = process;
        bool properties = object->GetPropertiesCount() == 3 && object->GetPropertiesCountWithoutCategories() == 2 &&
                          object->FindProperty("m_sLevel") == &process->m_sLevel && object->FindProperty("Game") == nullptr &&
                          process->m_sLevel.GetDisplayName().Equals("Level");
        process->m_sTitle = "Ms. PAC-MAN";
        process->m_sLevel.FromString("12");
        process->m_sLevel.FromString("12");
        check(properties && process->m_iChanges == 2, "nwObject: properties by offset, categories, invalidation");

        TestProcess *copy = (TestProcess *)process->CloneSafe();
        TestProcess *clone = (TestProcess *)process->Clone();
        bool copied = copy != nullptr && copy->m_sTitle.m_sValue.Equals("Ms. PAC-MAN") && copy->m_sLevel.m_sValue.Equals("12") &&
                      copy->Equals(process) && clone->Equals(process) && (copy->m_Flags & 8) != 0;
        delete copy;
        delete clone;
        check(copied, "nwObject: Serialize/Deserialize (CloneSafe) and Clone");

        Root::KillProcess(0, false);
        Root::Tick();
        Instruments::Profiler::profiling_point_t *update = Instruments::Profiler::m_pKernelModuleInst->GetProfilingPoint("NAMCOW_SYS_UPDATE");
        check(Root::m_pRunningProcesses[0] == nullptr && Root::ProcessExists("TestProcess") == -1 && update != nullptr && update->m_iCalls == 1,
              "Root::Tick: profiled update, process killed at the end of the frame");
    }

    {
        using NamcoWorksApi::Types::Color;
        Color red = Color::RED;
        float h, s, b;
        red.ToHSB(h, s, b);
        Color back;
        back.FromHSB(0.5f, 1.0f, 1.0f);
        Color half = Color::Interpolate(Color::BLACK, Color::WHITE, 0.5f);
        Color product = Color(200, 100, 50, 255) * Color(128, 255, 0, 255);
        bool colors = NamcoWorksApi::Types::CLAMP255(300) == 255 && NamcoWorksApi::Types::CLAMP255(-5) == 0 && h == 0.0f && s == 1.0f &&
                      b == 1.0f && back == Color::CYAN && half.r == 127 && half.a == 255 && product.r == 100 && product.g == 100 &&
                      product.b == 0 && Color(0x80112233).GetARGB() == 0x80112233u && Color::METALLIC_GOLD.GetARGB() == 0xffcd7f32u &&
                      Color(100, 100, 100, 7).GetWithAlpha(0.5f).a == 127;
        check(colors, "Color: clamping, HSB, interpolation, products, ARGB, named colours");
    }

    {
        using namespace NamcoWorksApi::Math;
        Rand::Seed(4357);
        double first = Rand::Gen();
        double second = Rand::Gen();
        int dice = Rand::GenInt(6);
        int ranged = Rand::GenInt2(3, 9);
        float r1 = 0.0f, r2 = 0.0f;
        bool solved = Utils::SolveEq2(1.0f, -3.0f, 2.0f, r1, r2);
        printf("    Rand(4357) %.8f %.8f  roots %g %g\n", first, second, r1, r2);
        bool maths = std::fabs(first - 0.66757648) < 1e-8 && std::fabs(second - 0.36908387) < 1e-8 && dice >= 0 && dice < 6 &&
                     ranged >= 3 && ranged <= 9 && solved && Utils::Sqrt(16.0f) == 4.0f && Utils::ClosestInteger(2.6f) == 3 &&
                     Utils::CheckEquals(1.0f, 1.000001f) && !Utils::CheckEquals(1.0f, 1.001f);
        check(maths, "Math: Mersenne Twister seeded 4357, square root, quadratic roots");

        Vector2 a(3.0f, 4.0f), b(0.0f, 0.0f), end(10.0f, 0.0f);
        Vector2 n = a;
        n.Normalise();
        Vector2 closest = Vector2::ClosestInSegment(b, end, Vector2(4.0f, 5.0f));
        Vector2 limited(-5.0f, 50.0f);
        limited.Limit(0.0f, 10.0f);
        bool vectors = a.Length() == 5.0f && Vector2::Dist(a, b) == 5.0f && a * Vector2(2.0f, 1.0f) == 10.0f &&
                       n.Equals(Vector2(0.6f, 0.8f)) && closest == Vector2(4.0f, 0.0f) &&
                       Vector2::DistToSegmentSquared(b, end, Vector2(12.0f, 0.0f)) == 4.0f &&
                       Vector2::IsOnTheSegment(b, end, Vector2(5.0f, 0.0f)) && !Vector2::IsOnTheSegment(b, end, Vector2(5.0f, 1.0f)) &&
                       !Vector2::IsOnTheSegment(b, end, Vector2(-1.0f, 0.0f)) && limited == Vector2(0.0f, 10.0f) &&
                       (a + Vector2::ONE) == Vector2(4.0f, 5.0f) && (-a) == Vector2(-3.0f, -4.0f) && (a / 2.0f) != a &&
                       Vector2::DistSquaredByScale(a, b, 2.0f, 1.0f) == 52.0f;
        check(vectors, "Vector2: lengths, dot product, normalising, segments, limits, operators");

        // Results of the game's own arm64 code for these inputs, bit for bit
        static const unsigned int det[] = {0x409a12d7};
        static const unsigned int inv[] = {0x3e971b80, 0xbf037ce8, 0x3e9083b1, 0xbe3085bc, 0x3f16a0ff, 0x3eaeb6f2, 0x3e665470, 0xbcdd2f49, 0x3d6fe67c, 0x3ee874e3, 0x3f23de3b, 0x3d30f2a3, 0xbe38d11c, 0xbdb23948, 0x3f0b91d6, 0x3f2eb6f3};
        static const unsigned int mul[] = {0x3fa9999a, 0x4004cccd, 0xbf066667, 0x3ee66666, 0xc0433333, 0x4011999a, 0xbf5ffffe, 0xbf200000, 0x3e866665, 0xbfd80000, 0x40173333, 0xbe19999b, 0x405ccccd, 0x40960001, 0xc092cccc, 0x40340000};
        static const unsigned int qmul[] = {0xbf70a3d7, 0xbca3d706, 0x3e7ffffe, 0xbe19999a};
        static const unsigned int tomat[] = {0xbe23d708, 0xbf000000, 0xbf47ae15, 0x00000000, 0x3e6147af, 0x3f4ccccd, 0xbf0a3d71, 0x00000000, 0x3f666667, 0xbe99999a, 0x33800000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x3f800000};
        static const unsigned int frommat[] = {0xbea294f3, 0xbefb4349, 0xbf4eec1f, 0x3f5db3d8};
        static const unsigned int cross[] = {0xc021999a, 0xbfba3d71, 0xbf47ae16};
        static const unsigned int norm[] = {0x3ddbb581, 0xbf1ba090, 0x3f496660};
        static const unsigned int normfast[] = {0x3ddb9c8c, 0xbf1b8ee3, 0x3f494f80};
        static const unsigned int tp[] = {0x3f733334, 0xc0a4cccd, 0x40ae6666};
        float m1v[16] = {1.5f, -0.25f, 0.75f, 0.0f, 0.5f, 2.0f, -1.25f, 0.0f, -0.75f, 0.375f, 1.125f, 0.0f, 3.0f, -2.5f, 0.625f, 1.0f};
        float m2v[16] = {0.3f, 1.7f, -0.9f, 0.2f, -1.1f, 0.4f, 0.6f, -0.3f, 0.8f, -0.5f, 1.3f, 0.1f, -0.7f, 0.9f, -1.2f, 1.4f};
        Matrix m1(m1v), m2(m2v), product;
        Quaternion q(0.1f, -0.7f, 0.3f, 0.6f), q2(-0.4f, 0.2f, 0.9f, -0.1f);
        Vector3 v(0.3f, -1.7f, 2.2f), w(-0.6f, 0.8f, 0.45f);
        auto same = [](const float *values, const unsigned int *expected, int count) {
            for (int i = 0; i < count; i++) {
                unsigned int b;
                memcpy(&b, &values[i], 4);
                if (b != expected[i])
                    return false;
            }
            return true;
        };
        float d = Matrix(m2).Determinant();
        Matrix inverse(m2);
        inverse.Invert();
        Matrix::Multiply(m1, m2, product);
        Quaternion qp = q * q2;
        Matrix fromQ = q.ToMatrix();
        Quaternion fromM;
        fromM.FromMatrix(m2);
        Vector3 c = v ^ w;
        Vector3 n3 = v;
        n3.Normalise();
        Vector3 nf = v;
        nf.NormaliseFast();
        Vector3 tp3 = m1.TransformPoint(v);
        bool exact = same(&d, det, 1) && same(inverse.m, inv, 16) && same(product.m, mul, 16) && same(&qp.x, qmul, 4) &&
                     same(fromQ.m, tomat, 16) && same(&fromM.x, frommat, 4) && same(&c.x, cross, 3) && same(&n3.x, norm, 3) &&
                     same(&nf.x, normfast, 3) && same(&tp3.x, tp, 3);
        check(exact, "Matrix, Quaternion, Vector3: bit-identical to the game for determinant, inverse, products, conversions");

        Matrix r;
        r.RotateZ(0.5f);
        Matrix back = r.Inverse();
        Matrix::Multiply(r, back, product);
        Matrix identityTranslate;
        identityTranslate.Translate(1.0f, 2.0f, 3.0f);
        Matrix frustum;
        frustum.SetFrustum(-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 10.0f);
        Matrix interpolated;
        Matrix ma, mb;
        ma.SetPosition(0.0f, 0.0f, 0.0f);
        mb.RotateY(1.0f);
        mb.SetPosition(10.0f, 0.0f, 0.0f);
        Matrix::Interpolate(ma, mb, 0.25f, interpolated);
        Vector3 up = Matrix().GetUp();
        bool matrices = product.Compare(Matrix::IDENTITY, 1e-5f) && !identityTranslate.m_bIdentity && identityTranslate.m[12] == 1.0f &&
                        frustum.m[15] == 1.0f && frustum.m[11] == -1.0f && interpolated.m[12] == 2.5f && interpolated.m[0] == 1.0f &&
                        up == Vector3::UNIT_Z;
        check(matrices, "Matrix: inverse, translation, frustum (last value 1), Interpolate moves only, GetUp of the identity is Z");

        static const unsigned int tscale[] = {0x3fe27889, 0xbe545e22, 0x3f88d678, 0x00000000, 0x3e16fb06, 0x3ed45e22, 0xbee4101c, 0x00000000, 0xbf29da67, 0x3e6ee9e7, 0x3f99f146, 0x00000000, 0x40400000, 0xc0200000, 0x3f200000, 0x3f800000};
        static const unsigned int rayBits[] = {0x3f733334, 0xc0a4cccd, 0x40ae6666, 0x3e5cd767, 0x3ddcd773, 0x3f78725b};
        static const unsigned int cubic[] = {0x3f9c5a1d, 0x3efae14b};
        Transform tr;
        tr.Set(m1v);
        tr.SetScaling(2.0f, 0.5f, 1.5f);
        Ray ray(Vector3(0.3f, -1.7f, 2.2f), Vector3(0.6f, 0.0f, 0.8f));
        ray.Transform(m1);
        Cubic cb = {1.25f, -0.5f, 0.75f, 2.0f};
        float cv[2] = {cb.eval(0.3f), cb.tangent(0.3f)};
        Vector2x fx;
        fx = Vector2(1.5f, -40.25f);
        Vector2x sum = fx + fx;
        bool more = same(tr.m, tscale, 16) && same(&ray.m_Origin.x, rayBits, 3) && same(&ray.m_Direction.x, rayBits + 3, 3) && same(cv, cubic, 2) &&
                    fx.x == 1536 && fx.y == 24320 && sum.y == -16896;
        check(more, "Transform, Ray, Cubic: bit-identical to the game; Vector2x 16-bit fixed point (-40.25 wraps)");
    }

    {
        using namespace NamcoWorks::System::Reflection;
        nw_property_float f;
        f.FromString("2.5");
        nw_property_int_hexa h(255);
        nw_property_check c;
        c.FromString("T");
        nw_property_color col;
        col.FromString("10, 20, 30");
        nw_property_list l("Easy;Normal;Hard");
        l = "Hard";
        nw_property_list bad("A;B");
        bad.FromString("C");
        nw_property_int_array ia;
        ia.FromString("4, 8, 15");
        void *data = nullptr;
        long long size = 0;
        ia.ToBufferData(&data, size);
        nw_property_int_array ib;
        ib.FromBufferData(data, size);
        delete[] (char *)data;
        nw_property_string_array sa;
        sa.m_Values.Add(String("PAC"));
        sa.m_Values.Add(String("MAN"));
        sa.ToBufferData(&data, size);
        nw_property_string_array sb;
        sb.FromBufferData(data, size);
        delete[] (char *)data;
        nw_property_string_list sl;
        sl.AddItem("one");
        sl.AddItem("two");
        sl.AddItem("one");
        sl.RemoveItem("one");
        nw_property_object o;
        printf("    %s %s %s %s %s %s [%s] %s\n", f.ToString().c_str(), h.ToString().c_str(), c.ToString().c_str(),
               col.ToString().c_str(), l.ToString().c_str(), bad.ToString().c_str(), ib.ToString().c_str(), sl.m_sValue.c_str());
        bool props = f.ToString().Equals("2.500") && (float)f == 2.5f && h.ToString().Equals("0xFF") && (bool)c &&
                     col.ToString().Equals("10, 20, 30, 255") && l.m_iIndex == 2 && l.ToString().Equals("Hard") &&
                     bad.ToString().Equals("error") && ib.ToString().Equals("4, 8, 15") && sb.ToString().Equals("PAC;MAN") &&
                     sl.m_sValue.Equals("two;") && o.ToString().Equals("(none)") && sizeof(void *) == 8;
        check(props, "nw_property: float, hexadecimal, check, colour, list, arrays, string list, object");

        nw_property_vector2 v2;
        v2.FromString("1.5, -2");
        nw_property_vector3 v3;
        v3.FromString("0.25, 4, -8.5");
        nw_property_vector3_array va;
        va.m_Values.Add(NamcoWorksApi::Math::Vector3(1, 2, 3));
        va.m_Values.Add(NamcoWorksApi::Math::Vector3(-4, 5, -6));
        va.ToBufferData(&data, size);
        nw_property_vector3_array vb;
        vb.FromBufferData(data, size);
        delete[] (char *)data;
        NamcoWorksApi::Math::Vector4 white = NamcoWorksApi::Types::Color::WHITE.ToVec4();
        NamcoWorksApi::Math::Rand::Seed(4357);
        NamcoWorksApi::Types::Color hue = NamcoWorksApi::Types::Color::RandomHue();
        printf("    %s  %s  %s  hue %d,%d,%d\n", v2.ToString().c_str(), v3.ToString().c_str(), vb.ToString().c_str(), hue.r, hue.g, hue.b);
        bool vectorProps = v2.ToString().Equals("1.500, -2.000") && v3.ToString().Equals("0.250, 4.000, -8.500") && size == 24 &&
                           vb.m_Values.m_nCount == 2 && vb.m_Values[1] == NamcoWorksApi::Math::Vector3(-4, 5, -6) &&
                           vb.ToString().Equals("Vector3[2]") && white.x == 1.0f && white.w == 1.0f && hue.r == 1 && hue.g == 0 && hue.b == 255 && hue.a == 255;
        check(vectorProps, "nw_property: vector2, vector3, vector3 array; Color to Vector4, random hue");
    }

    initApkManager(argv[1]);
    ApkManager *apk = ApkManager::m_pInstance;
    apk->OpenAPK();
    check(apk->GetAPKArchive() != nullptr, "ApkManager::OpenAPK");
    if (apk->GetAPKArchive() == nullptr)
        return 1;
    printf("      %d entries indexed\n", apk->m_FileIndices.Count());

    const char *names[] = { "assets/framework_critical/resolutions", "assets/generic/freeTrialsCount.dat",
                            "assets/generic/sounds/die.wav", "AndroidManifest.xml" };
    for (const char *name : names) {
        unz_file_info info;
        bool found = apk->ZipFileStat(name, &info) == 0;
        unzFile file = found ? apk->ZipFileOpen(name, 1) : nullptr;
        long total = 0;
        char buffer[4096];
        int got;
        while (file != nullptr && (got = unzReadCurrentFile(file, buffer, sizeof(buffer))) > 0)
            total += got;
        printf("      %s: %lu bytes, read %ld\n", name, found ? (unsigned long)info.uncompressed_size : 0ul, total);
        check(found && file != nullptr && total == (long)info.uncompressed_size, name);
    }
    check(apk->ZipFileStat("assets/does_not_exist", nullptr) == -1, "ZipFileStat of a missing file");

    {
        unz_file_info info;
        bool file = zip_stat(apk->GetAPKArchive(), "assets/generic/sounds/die.wav", 0, &info) == 0 && info.uncompressed_size == 26026;
        bool folder = zip_stat(apk->GetAPKArchive(), "assets/generic/sounds", 0, &info) == 0 && (info.flag & 0x4000) != 0;
        bool missing = zip_stat(apk->GetAPKArchive(), "assets/nothing_here", 0, &info) == -1;
        check(file && folder && missing, "zip_stat: file, folder, missing");
    }

    {
        NamcoWorksApi::Streams::ZipFileStream stream("assets/framework_critical/resolutions");
        bool opened = stream.Open(NamcoWorksApi::Streams::Stream::OPEN_READ);
        check(opened && stream.m_nHeaderSize == 6 && stream.Size() == 80, "ZipFileStream: encrypted file, header 6, size 80");
        char line[128] = {};
        if (opened)
            stream.ReadLineCRLF(line, sizeof(line));
        printf("      first line: %s\n", line);
        check(String(line) == "480|320|-1|-1|100|unnamed", "ZipFileStream: decrypted text");
    }
    {
        NamcoWorksApi::Streams::ZipFileStream stream("assets/generic/sounds/die.wav");
        bool opened = stream.Open(NamcoWorksApi::Streams::Stream::OPEN_READ);
        char riff[5] = {};
        if (opened)
            stream.ReadBuffer(riff, 4);
        check(opened && stream.m_nHeaderSize == 0 && stream.Size() == 26026 && String(riff) == "RIFF", "ZipFileStream: plain file");
    }
    {
        NamcoWorksApi::Streams::MemStream memory;
        memory.Open(NamcoWorksApi::Streams::Stream::OPEN_WRITE);
        memory.WriteUInt32(0x12345678);
        memory.WriteString("maze");
        memory.WriteFloat(1.5f);
        memory.Seek(NamcoWorksApi::Streams::Stream::SEEK_POS_BEGIN, 0);
        char text[16];
        unsigned int value = memory.ReadUInt32();
        memory.ReadString(text);
        float number = memory.ReadFloat();
        check(memory.Size() == 13 && value == 0x12345678 && String(text) == "maze" && number == 1.5f, "MemStream: write, seek, read");
    }
    {
        String path = NamcoWorksApi::Streams::RMSStream("apktest.tmp").GetRMSPath() + String("apktest.tmp");
        FILE *file = fopen(path.c_str(), "wb");
        const char *plain = "alumocsaved";
        for (const char *c = plain; *c != 0; c++)
            fputc((unsigned char)((unsigned char)*c << 3 | (unsigned char)*c >> 5), file);
        fclose(file);
        NamcoWorksApi::Streams::DiskFileStream disk(path.c_str());
        bool opened = disk.Open(NamcoWorksApi::Streams::Stream::OPEN_READ);
        char text[16] = {};
        if (opened)
            disk.ReadBuffer(text, disk.Size());
        disk.Close();
        check(opened && disk.m_nHeaderSize == 6 && String(text) == "saved", "DiskFileStream: encrypted file");
        NamcoWorksApi::Streams::RMSStream save("apktest.tmp");
        check(save.Open(NamcoWorksApi::Streams::Stream::OPEN_READ) && save.Size() == 11, "RMSStream: file in the save folder");
        save.Close();
        remove(path.c_str());
    }

    {
        char *internal = JavaCallback_GetInternalPath();
        String prefsFolder = NamcoWorks::System::IO::Paths::GetLocation(internal) + String("/shared_prefs");
        JavaCallback_CreateFolder(NamcoWorks::System::IO::Paths::GetLocation(internal).c_str(), "shared_prefs");
        String prefs = prefsFolder + String("/apktest.xml");
        FILE *file = fopen(prefs.c_str(), "wb");
        fputs("<?xml version='" "1.0' encoding='utf-8' standalone='yes' ?>\n<map>\n    <boolean name=\"Sound\" value=\"true\" />\n"
              "    <int name=\"Level\" value=\"7\" />\n    <string name=\"Achievements\">a&amp;b</string>\n</map>\n", file);
        fclose(file);
        bool no = false;
        int zero = 0;
        bool exists = JavaCallback_SharedPreferences_Exists("apktest") && !JavaCallback_SharedPreferences_Exists("missing");
        bool flag = JavaCallback_SharedPreferences_GetBool("apktest", "Sound", &no) && !JavaCallback_SharedPreferences_GetBool("apktest", "IsFirstGameStart", &no);
        int ten = 10;
        bool number = JavaCallback_SharedPreferences_GetInt("apktest", "Level", &zero) == 7 && JavaCallback_SharedPreferences_GetInt("apktest", "MaxLevel", &ten) == 10;
        char *text = JavaCallback_SharedPreferences_GetString("apktest", "Achievements", nullptr);
        bool string = text != nullptr && String(text) == "a&b";
        free(text);
        remove(prefs.c_str());
        check(exists && flag && number && string, "SharedPreferences: Android preferences file");
        char *first = GetUDID();
        char *second = GetUDID();
        check(strlen(first) == 16 && strcmp(first, second) == 0, "GetUDID: 16 hex digits, the same each time");
        free(first);
        free(second);
        free(internal);
    }

    {
        using namespace NamcoWorks::System;
        using NamcoWorks::System::IO::Paths;
        using NamcoWorks::System::IO::FileDescriptor;
        using NamcoWorksApi::Types::String;

        bool paths = Paths::GetLocation("generic/sounds/die.wav") == "generic/sounds" && Paths::GetLocation("/").Equals("/") &&
                     Paths::GetLocation("/480x320").Equals("") && Paths::GetFilename(String("/480x320")).Equals("/480x320") &&
                     Paths::GetFilename(String("a\\b.png")).Equals("b.png") && Paths::GetExtension(String("a.b.PNG")).Equals("PNG") &&
                     Paths::ConcatNameWithPath(String("assets"), String("generic")).Equals("assets/generic") &&
                     Paths::ConcatNameWithPath(String("a//"), String("/b")).Equals("a/b") &&
                     !Paths::HasExtension(String("a.png"), String("png"));
        check(paths, "Paths: folder, name, extension, joining (as the game does them)");

        FileDescriptor image("framework_critical\\default.png");
        FileDescriptor text(String("generic/tunableValues.txt"));
        bool descriptors = image.m_sLocation.Equals("framework_critical/") && image.m_sFileName.Equals("default.png") &&
                           image.m_eType == IO::FILE_TYPE_IMAGE && text.m_eType == IO::FILE_TYPE_UNKNOWN &&
                           image.SameAs(FileDescriptor("FRAMEWORK_CRITICAL/Default.png"));
        check(descriptors, "FileDescriptor: folder and name, type from the extension, comparison");

        Kernel::Root::LoadModule("ResourceManager");
        Resources::ResourceManager *manager = Resources::ResourceManager::m_pKernelModuleInst;
        bool loaded = manager != nullptr && Kernel::Root::ModuleExists("ResourceManager") != -1;
        check(loaded, "ResourceManager: loaded as a kernel module");
        if (loaded) {
            IO::FileSystem *files = manager->GetFileSystem();
            NamcoWorksApi::Types::Array<String> &search = files->GetSearchPaths();
            String internal = files->GetDownloadPath();
            bool order = search.Count() == 6 && search[0] == internal && search[1].Equals("assets") &&
                         search[2] == IO::Paths::ConcatNameWithPath(internal, String("generic")) && search[3].Equals("assets/generic") &&
                         search[4].Equals("assets/framework_critical") && search[5].Equals("assets/framework_editor");
            for (int i = 0; i < search.Count(); i++)
                printf("      search path %d: %s\n", i, search[i].c_str());
            check(order, "FileSystem: search paths in the game's order");

            printf("      header.bin: %d resources\n", manager->m_ResourceInfos.Count());
            int *calibri = (int *)manager->GetResourceProperty(String("framework_critical/calibri_bold_H13.png"), 1, 4);
            int *nullImage = (int *)manager->GetResourceProperty(String("x/framework_critical/null.png"), 1, 4);
            int *missing = (int *)manager->GetResourceProperty(String("framework_critical/calibri_bold_H13.png"), 2, 4);
            bool info = manager->m_ResourceInfos.Count() == 332 &&
                        manager->m_ResourceInfos[0].GetResourceFileName().Equals("framework_critical/calibri_bold_H13.png") &&
                        calibri != nullptr && *calibri == 1 && nullImage != nullptr && *nullImage == 0 && missing == nullptr;
            check(info, "ResourceManager: header.bin read through RawImporter, properties by quality and type");

            FileDescriptor trials("generic/freeTrialsCount.dat", (IO::FileType_t)7);
            Resources::ResourceItem *item = manager->GetResource(trials);
            bool raw = item != nullptr && item->m_pData != nullptr && item->m_pData->m_nDataSize == 1 &&
                       item->m_pData->m_iIdentifier.m_iValue == -1 && item->m_pData->m_sSource.m_sValue.Equals("generic/freeTrialsCount.dat") &&
                       item->m_FileDescriptor.m_eStorage == IO::FILE_STORAGE_APK && item->m_FileDescriptor.m_sSearchPath.Equals("assets/") &&
                       manager->GetResource(trials) == item && trials.m_sSearchPath.Equals("assets/");
            check(raw, "ResourceManager: raw file (1 byte after its encryption header) loaded once, from assets/");

            FileDescriptor tunables(String("generic/tunableValues.txt"), (IO::FileType_t)10);
            Resources::ResourceItem *textItem = manager->GetResource(tunables);
            bool textOk = textItem != nullptr && textItem->m_pData != nullptr && textItem->m_pData->IsKindOf((char *)"TextResource");
            if (textOk) {
                Importers::TextResource *resource = (Importers::TextResource *)textItem->m_pData;
                String line = resource->ReadLine();
                printf("      tunableValues.txt, first line: %s\n", line.c_str());
                textOk = line.Length() > 0 && !resource->IsFinished() && resource->m_nPos == line.Length() + 1;
            }
            check(textOk, "TextImporter: text resource read by lines");

            FileDescriptor sound("generic/sounds/die.wav");
            int before = manager->m_LoadedResources.Count();
            bool noImporter = manager->GetResource(sound) == nullptr && manager->m_LoadedResources.Count() == before &&
                              files->FileExists((char *)"generic/sounds/die.wav", true) &&
                              !files->FileExists((char *)"generic/sounds/none.wav", true) &&
                              !files->FolderExists((char *)"generic/sounds", true);
            check(noImporter, "FileSystem: file lookups, no folders in the .apk; a type no importer takes is not kept");

            {
                using NamcoWorks::System::Importers::ImageData;
                FileDescriptor arrowFile("generic/ingame/ingame_controller_update/16x16_arrow_active.png");
                Resources::ResourceItem *arrowItem = manager->GetResource(arrowFile);
                ImageData *arrow = arrowItem != nullptr ? (ImageData *)arrowItem->m_pData : nullptr;
                bool png = arrow != nullptr && arrow->IsKindOf((char *)"ImageData") && (int)arrow->m_iWidth == 16 &&
                           (int)arrow->m_iHeight == 16 && (int)arrow->m_iInternalFormat == 0x1908 && (int)arrow->m_iDataSize == 16 * 16 * 4 &&
                           arrow->m_nTextureWidth == 16 && arrow->m_nUnpackAlignment == 1 && arrow->HasAlpha();
                if (png) {
                    NamcoWorksApi::Types::Color bottom = arrow->GetPixel(0, 15), top = arrow->GetPixel(0, 0);
                    printf("      16x16_arrow_active.png: row 15 %d,%d,%d,%d  row 0 %d,%d,%d,%d\n", bottom.r, bottom.g, bottom.b, bottom.a, top.r, top.g, top.b, top.a);
                    png = bottom.r == 255 && bottom.g == 129 && bottom.b == 96 && bottom.a == 0 && top.r == 255 && top.g == 131 &&
                          top.b == 96 && top.a == 115 && !(bool)arrow->m_bAutoMipmaps && (int)arrow->m_nMagFiltering == 1 &&
                          (int)arrow->m_nMinFiltering == 1 && arrow->m_iInternalFormat.ToString().Equals("GL_RGBA");
                }
                check(png, "ImageImporter: PNG with alpha, rows bottom up, texture settings from header.bin");

                FileDescriptor previewFile("generic/my_mazes_embedded/maze_01/image/preview_133x148.png");
                Resources::ResourceItem *previewItem = manager->GetResource(previewFile);
                ImageData *preview = previewItem != nullptr ? (ImageData *)previewItem->m_pData : nullptr;
                bool rgb = preview != nullptr && (int)preview->m_iWidth == 133 && (int)preview->m_iHeight == 148 &&
                           (int)preview->m_iInternalFormat == 0x1907 && (int)preview->m_iDataSize == 133 * 148 * 4 &&
                           preview->m_nTextureWidth == 256 && preview->m_nTextureHeight == 256;
                if (rgb) {
                    unsigned char *pixel = preview->m_pPixels + (7 * 133 + 5) * 3;
                    rgb = pixel[0] == 3 && pixel[1] == 42 && pixel[2] == 127;
                }
                check(rgb, "ImageImporter: PNG without alpha packed to RGB (the size stays the RGBA size)");

                ImageData filled(3, 2, NamcoWorksApi::Types::Color(10, 20, 30, 40));
                NamcoWorksApi::Types::Color red = NamcoWorksApi::Types::Color::RED;
                filled.SetPixel(2, 1, red, -1);
                filled.m_iInternalFormat.FromString("GL_RGB");
                bool image = (int)filled.m_iDataSize == 24 && filled.GetPixel(0, 0).r == 10 && filled.GetPixel(2, 1) == red &&
                             filled.GetPixel(3, 0).a == 0 && filled.GetPixelf(1.99f, 0.75f) == red &&
                             (int)filled.m_iInternalFormat == 0x1907 && filled.m_bCompressed.ToString().Equals("No") &&
                             filled.m_iWrapping.GetItemNames().Count() == 2 && filled.m_iInternalFormat.FindValue(0x8d64) == 4;
                check(image, "ImageData: pixels, enum and bool properties by name and value");
            }

            {
                // a .fnt through the resource manager, its faces from the .apk, as the game starts them (88 DPI, fixed)
                using namespace NamcoWorks::System::Importers;
                TrueTypeFace::LoadFreetypeLibrary(nullptr);
                FontTtf::SetDPI(88);
                FontTtf::SetUseFixedDPI(true);
                FileDescriptor fontFile("generic/fonts/ttf/DroidFontFamilyMedium.fnt", IO::FILE_TYPE_FNT);
                Resources::ResourceItem *fontItem = manager->GetResource(fontFile);
                FontTtf *font = fontItem != nullptr ? (FontTtf *)fontItem->m_pData : nullptr;
                bool loaded = font != nullptr && font->IsKindOf((char *)"FontTtf") && font->m_Faces.Count() == 9 &&
                              FontTtf::m_TTF_Fonts.Count() == 1 && font->m_Faces[0] != nullptr &&
                              String(font->m_Faces[0]->m_pFace->family_name).Equals("Press Start 2P");
                std::string summary;
                if (loaded) {
                    char text[256];
                    snprintf(text, sizeof text, "metrics %d,%d,%d,%d,%d\n", font->GetSize(), font->GetSpaceSize(), font->GetMinBase(),
                             font->GetFontHeight(), font->GetLetterSpacing());
                    summary += text;
                    // "Ms. PAC-MAN 1UP あ日本 Ж" as packed UTF-8 characters
                    static const unsigned int characters[] = { 0x4d, 0x73, 0x2e, 0x20, 0x50, 0x41, 0x43, 0x2d, 0x4d, 0x41, 0x4e, 0x20,
                        0x31, 0x55, 0x50, 0x20, 0xe38182, 0xe697a5, 0xe69cac, 0x20, 0xd096 };
                    for (unsigned int c : characters) {
                        FontTtf::_tTrueTypeGlyph *g = font->GetGlyphByChar(c, true, true, false);
                        NamcoWorksApi::Types::nwRectT<int> block;
                        if (g->m_pBlock != nullptr)
                            block = *g->m_pBlock;
                        snprintf(text, sizeof text, "%x:%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", c, (int)g->m_bLoaded, g->m_iPage,
                                 g->m_nGlyphIndex, g->m_iAdvance, g->m_iWidth, g->m_iHeight, g->m_iBearingX, g->m_iBearingY,
                                 g->m_pBlock != nullptr ? 1 : 0, block.left, block.top, block.right, block.bottom);
                        summary += text;
                    }
                    snprintf(text, sizeof text, "pages %d\n", font->m_Pages.Count());
                    summary += text;
                    for (int i = 0; i < font->m_Pages.Count(); i++) {
                        FontTtf::_tGlyphPage *page = font->m_Pages[i];
                        unsigned long long pixels = 0xcbf29ce484222325ull, image = 0xcbf29ce484222325ull;
                        for (int k = 0; k < 512 * 512; k++) {
                            pixels = (pixels ^ page->m_pPixels[k]) * 0x100000001b3ull;
                            image = (image ^ page->m_pImage->m_pPixels[k]) * 0x100000001b3ull;
                        }
                        snprintf(text, sizeof text, "page %d free %d rows %d pixels %016llx image %016llx w %d h %d size %d fmt %x %x\n", i,
                                 page->m_iFreeHeight, page->m_Rows.Count(), pixels, image, (int)page->m_pImage->m_iWidth,
                                 (int)page->m_pImage->m_iHeight, (int)page->m_pImage->m_iDataSize,
                                 (int)page->m_pImage->m_iTextureFormat, (int)page->m_pImage->m_iInternalFormat);
                        summary += text;
                        for (int r = 0; r < page->m_Rows.Count(); r++) {
                            FontTtf::_tGlyphRow *row = page->m_Rows[r];
                            snprintf(text, sizeof text, " row %d %d %d %d used %d blocks %d\n", row->m_Rect.left, row->m_Rect.top,
                                     row->m_Rect.right, row->m_Rect.bottom, row->m_iUsed, row->m_Blocks.Count());
                            summary += text;
                        }
                    }
                }
                unsigned long long hash = 0xcbf29ce484222325ull;
                for (char c : summary)
                    hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
                printf("      DroidFontFamilyMedium.fnt: %d faces, size %d, font height %d, glyph pages hash %016llx\n",
                       loaded ? font->m_Faces.Count() : 0, loaded ? font->GetSize() : 0, loaded ? font->GetFontHeight() : 0, hash);
                // the hash is of the same summary made from the game's own FontTtf and FreeType (run in an emulator) with the
                // values its importer reads from this file
                check(loaded && hash == 0x696c928846198e48ull && summary.size() == 1113,
                      "FontTtf: .fnt read (9 faces, size 24, letter spacing never read), glyphs and pages bit-identical to the game");
                NamcoWorksApi::Types::nwRectT<int> metrics;
                bool more = loaded && font->GetCharacterMetrics(0x41, &metrics) == 25 && metrics.right == 29 && metrics.bottom == 25 &&
                            font->GetKerningPair(0x41, 0x56) == 0 && font->GetKerningPair(0, 0x41) == 0 &&
                            NamcoWorksApi::Types::Unicode::UTF8ToUTF32(0xe38182) == 0x3042 &&
                            NamcoWorksApi::Types::Unicode::UTF8ToUTF32(0xc0) == 0xc0 && ExtendedHeight(25) == 27 &&
                            StrCaseStr("DroidSans-BOLD", "bold") != nullptr;
                check(more, "FontTtf: character metrics, kerning (letter spacing without it), UTF-8 decoding, row heights");
            }

            manager->UnloadResource(item);
            bool queued = manager->GetLoadedResource(trials) == nullptr && manager->ResourceExistsInMemory(trials);
            for (int i = 0; i < 5; i++)
                manager->OnTick(16);
            bool waited = manager->m_UnloadQueue.Count() == 1;
            manager->OnTick(16);
            bool unloaded = manager->m_UnloadQueue.Count() == 0 && !manager->ResourceExistsInMemory(trials);
            check(queued && waited && unloaded, "ResourceManager: unload queue emptied on the sixth frame");

            {
                // every .mmg in the .apk through the resource manager, with its image; the summary is the same as one made
                // from the game's own LoadMMG and TinyXML (run in an emulator) for these files
                using namespace NamcoWorks::System::Importers::Momonga;
                std::vector<std::string> names;
                typedef NamcoWorksApi::Types::HashMap<String, int> Index;
                for (Index::RBTree *node = Index::ParentLastFirst(apk->m_FileIndices.m_pRoot); node != nullptr;
                     node = Index::ParentLastNext(node)) {
                    std::string name = node->key.c_str();
                    if (name.size() > 11 && name.compare(0, 7, "assets/") == 0 && name.compare(name.size() - 4, 4, ".mmg") == 0)
                        names.push_back(name.substr(7));
                }
                std::sort(names.begin(), names.end());
                std::string summary;
                int sprites = 0, images = 0, hyperframes = 0;
                for (const std::string &name : names) {
                    int first = manager->m_LoadedResources.Count();
                    FileDescriptor spriteFile(name.c_str(), IO::FILE_TYPE_MMG);
                    Resources::ResourceItem *spriteItem = manager->GetResource(spriteFile);
                    MomongaSprite *m = spriteItem != nullptr ? (MomongaSprite *)spriteItem->m_pData : nullptr;
                    if (m == nullptr || !m->IsKindOf((char *)"MomongaSprite"))
                        continue;
                    sprites++;
                    if (m->m_pImage != nullptr && (int)m->m_pImage->m_iWidth > 0)
                        images++;
                    summary += DumpSprite(m, &hyperframes);
                    for (int i = first; i < manager->m_LoadedResources.Count(); i++)
                        manager->UnloadResource(manager->m_LoadedResources[i]);
                    for (int i = 0; i < 6; i++)
                        manager->OnTick(16);
                }
                unsigned long long hash = 0xcbf29ce484222325ull;
                for (char c : summary)
                    hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
                printf("      %d sprites (%d with their image, %d hyperframe entries), summary %zu bytes, hash %016llx\n",
                       sprites, images, hyperframes, summary.size(), hash);
                check(sprites == 250 && images == 250 && hash == 0xfca02ad636ab97aeull && summary.size() == 1849377,
                      "MomongaImporter: all 250 .mmg sprites (TinyXML 2.5.3) read as the game reads them, images loaded");
            }

            {
                // every language's text pack and its special words, through the resource manager; the summary is the
                // same as one made from the game's own TextManager (run in an emulator) for these files
                using NamcoWorks::System::Text::TextManager;
                static const char *languages[] = { "DE", "EN", "ES", "FR", "IT", "JP", "PT-BR" };
                std::string summary;
                int texts = 0, keysWithWords = 0;
                bool loaded = true;
                for (const char *language : languages) {
                    TextManager *manager = new TextManager();
                    manager->SetDefaultLanguage(language);
                    manager->LoadSystemLanguage();
                    loaded = loaded && TextManager::m_pKernelModuleInst == manager && manager->GetStringCount() > 0;
                    texts += manager->GetStringCount();
                    keysWithWords += manager->m_SpecialWords.Count();
                    for (int i = 0; i < manager->GetStringCount(); i++) {
                        summary += manager->GetStringKey(i)->c_str();
                        summary += "=";
                        const char *text = manager->GetString(i)->c_str();
                        summary += text != nullptr ? text : "(nil)";
                        summary += "\n";
                    }
                    for (int i = 0; i < manager->m_SpecialWords.Count(); i++) {
                        NamcoWorksApi::Types::StringUTF8 *text = manager->GetString(*manager->m_SpecialWords[i].key);
                        summary += "W ";
                        summary += text->c_str() != nullptr ? text->c_str() : "(nil)";
                        summary += "\n";
                    }
                    delete manager;
                }
                unsigned long long hash = 0xcbf29ce484222325ull;
                for (char c : summary)
                    hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
                printf("      7 languages, %d texts, %d with special words, summary %zu bytes, hash %016llx\n", texts,
                       keysWithWords, summary.size(), hash);
                check(loaded && TextManager::m_pKernelModuleInst == nullptr && hash == 0x8b292402d4871049ull && summary.size() == 234056,
                      "TextManager: every language's texts and special words read as the game reads them");
            }

            Kernel::Root::StopModule("ResourceManager");
            check(Resources::ResourceManager::m_pKernelModuleInst == nullptr, "ResourceManager: unloaded with the module");
        }
    }

    {
        // TextRenderer with a made-up font: measuring, cutting to fit, every character's place (with line breaks and
        // alignment) and blocks of text and images, the same as the game's own TextRenderer gives
        std::string summary = TextLayoutCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      layout summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0x04a248d64e6da015ull && summary.size() == 19009,
              "TextRenderer: line breaks, alignment, measuring, \"...\" cutting and text blocks as the game lays them out");
    }

    {
        std::string summary = GrinTreeCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      Grin script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0x8297176eb1660b11ull && summary.size() == 24087,
              "Grin items: parents and owners, unique IDs, moves, searches, painting, touches, updates, saving and reading back");
    }

    {
        std::string summary = WidgetCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      widget script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0xc24f9b08423bf95eull && summary.size() == 45395,
              "Widgets: layouts, client areas, scrolling, dynamic layouts, touches, focus, properties and layers as the game does them");
    }

    {
        std::string summary = LayersCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      layers script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0x2c532575e62f6706ull && summary.size() == 17253,
              "Layers and layered widgets: properties, sizes, nine-grid offsets, sprite parts, states, copies and deletions as the game does them");
    }

    {
        std::string summary = LayersCheck::AppearanceSummary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      appearance script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0x1e2340985bd925aaull && summary.size() == 8162,
              "Appearance: colours, fonts, and the layers cut from the skin as the game makes them");
    }

    {
        std::string summary = DesktopCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      desktop script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0x0a3c805e6c876eb6ull && summary.size() == 46092,
              "Desktop: touches, gestures, input events, keys, modal and full screen widgets and the timer as the game handles them");
    }

    {
        std::string summary = StandardCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      standard widgets script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0xda3b55c25904645eull && summary.size() == 61231,
              "Standard widgets: windows, buttons, labels, frames and size handles made, touched, updated and deleted as the game does them");
    }

    {
        std::string summary = RichTextCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      rich text script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        check(hash == 0x6a9e2a73d2a5c4f2ull && summary.size() == 34539,
              "Rich text: markup read into blocks and laid out into regions and hyperlinks, links pressed and followed, as the game does them");
    }

    {
        std::string summary = PageCheck::Summary();
        unsigned long long hash = 0xcbf29ce484222325ull;
        for (char c : summary)
            hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
        printf("      pages script summary %zu bytes, hash %016llx\n", summary.size(), hash);
        bool same = hash == 0x4ca0e6dcf5fe4d72ull && summary.size() == 13880;
        check(same, "Pages and the game process: pages shown through the loading page, page history, registry keys, as the game does them");
        if (!same) {
            FILE *file = fopen("pages_summary.txt", "wb");
            if (file != nullptr) {
                fwrite(summary.data(), 1, summary.size(), file);
                fclose(file);
                printf("      written to pages_summary.txt\n");
            }
        }
    }

    {
        using namespace NamcoWorks::System::Rendering;
        using NamcoWorksApi::Types::Color;
        using NamcoWorksApi::Types::nwRectT;
        // Results of the game's own arm64 code for this state, bit for bit
        static const unsigned int drawtexi[] = {0x40800000, 0x428b0000, 0x423c0000, 0x42700000, 0x42080000, 0x41600000, 0x43480000, 0x3d800000, 0x41c40000, 0x423c0000, 0x43160000, 0x42200000, 0x41600000, 0x43480000, 0x3e400000, 0x42820000, 0x42fe0000, 0x428a0000, 0x41400000, 0x421c0000, 0x43480000, 0x3d800000, 0x41a00000, 0x42fe0000, 0x43200000, 0x42ac0000, 0x421c0000, 0x43480000, 0x3e400000, 0x3f700000, 0x3f700000, 0x3f300000, 0x3f300000, 0x40c00000, 0x00000000, 0x40000000, 0x3f800000, 0x40000000, 0x40400000, 0x3f800000};
        static const int clip[] = {12, 22, 87, 142};
        TestRenderer *renderer = new TestRenderer();
        RenderContext *context = new RenderContext();
        context->m_PresentRect = nwRectT<int>(0, 0, 480, 320);
        renderer->m_pCurrentContext = context;
        renderer->Start();
        NamcoWorks::System::Importers::ImageData *texture = new NamcoWorks::System::Importers::ImageData();
        texture->m_nTextureWidth = 128;
        texture->m_nTextureHeight = 64;
        int unit = 0;
        renderer->SetTexture(unit, texture);
        renderer->SetRasterPos(5, 7);
        renderer->SetRasterScale(1.5f, 2.0f);
        renderer->SetColorModulate(200, 150, 100, 255);
        renderer->SetColor(255, 128, 64, 200);
        renderer->SetRasterFillMode(RASTER_FILL_GRADIENT);
        renderer->SetRasterGradientColors(Color(255, 0, 0, 255), Color(0, 255, 0, 255), Color(0, 0, 255, 255), Color(255, 255, 255, 255));
        renderer->m_GradientRect = nwRectT<int>(0, 0, 100, 80);
        renderer->m_Clip = nwRectT<int>(10, 10, 290, 190);
        renderer->DrawTexi(10, 20, 30, 40, 8, 4, 16, 16, 1, 3);
        float flat[64];
        int n = renderer->m_RasterVertices.m_nCount, k = 0;
        flat[k++] = (float)n;
        for (int i = 0; i < n; i++) {
            VertexFormat::VT_V2FC4BT2F &v = renderer->m_RasterVertices[i];
            flat[k++] = v.x; flat[k++] = v.y;
            for (int c = 0; c < 4; c++) flat[k++] = v.color[c];
            flat[k++] = v.u;
        }
        for (int i = 0; i < n; i++) flat[k++] = renderer->m_RasterVertices[i].v;
        flat[k++] = (float)renderer->m_RasterIndices.m_nCount;
        for (int i = 0; i < renderer->m_RasterIndices.m_nCount; i++) flat[k++] = renderer->m_RasterIndices[i];
        bool drawn = k == (int)(sizeof(drawtexi) / 4);
        for (int i = 0; drawn && i < k; i++) {
            unsigned int b;
            memcpy(&b, &flat[i], 4);
            drawn = b == drawtexi[i];
        }
        check(drawn, "Renderer: DrawTexi batched (flip, slant, scale, colour modulate, gradient) bit-identical to the game");
        nwRectT<int> r = renderer->SetClip(3, 4, 50, 60, false);
        bool clipped = r.left == clip[0] && r.top == clip[1] && r.right == clip[2] && r.bottom == clip[3] && renderer->IsScissorTestEnabled() &&
                       renderer->m_RasterVertices.m_nCount == 0;
        printf("      clip %d,%d,%d,%d\n", r.left, r.top, r.right, r.bottom);
        check(clipped, "Renderer: SetClip scaled outwards, within the clip and screen, scissor on, batch drawn first");
        renderer->PushRasterPos();
        renderer->PushColor();
        renderer->SetRasterPos(1, 2);
        renderer->SetColor(Color::BLUE);
        renderer->PopColor();
        renderer->PopRasterPos();
        int rx, ry;
        renderer->GetRasterPos(rx, ry);
        bool stacks = rx == 5 && ry == 7 && renderer->m_Color.r == 255 && renderer->m_Color.a == 200 && renderer->m_pDefaultTexture != nullptr &&
                      renderer->m_pDefaultTexture->m_iWidth == 4 && renderer->m_nTexturesMade == 1 && renderer->GetDescription().Equals("Abstract Renderer") &&
                      !renderer->EnableMatrixPalette(true) && renderer->EnableMatrixPalette(true) && VertexFormat::__struct_sizes[4] == 20;
        check(stacks, "Renderer: default texture, raster position and colour stacks, state setters, vertex formats");
        renderer->Stop();
        delete texture;
        delete renderer;
        delete context;
    }

    {
        // the renderer against a stand-in driver that logs every GL call; the hashes are of the game's own calls
        // for the same operations (its renderer run in an emulator)
        struct GLScenario { const char *name; int lines; unsigned long long hash; const char *ops; };
        static const GLScenario scenarios[] = {
            { "OpenGL ES 1.1 renderer: state changes (depth, blending, culling, stencil, matrices, arrays, alpha test, combiners, viewport) make the game's GL calls", 362, 0x264bd66dc866cdb6ull,
              "start\ndepthfunc 0\ndepthfunc 1\ndepthfunc 1\ndepthfunc 2\ndepthfunc 3\ndepthfunc 4\ndepthfunc 0\ndepthfunc 2\ndepthwrite 1\ndepthwrite 1\ndepthwrite 0\n"
              "blend 2 3\nblend 1 0\nblend 3 0\nblend 4 0\nblend 5 0\nblend 6 0\nblend 7 0\nblend 8 0\nblend 0 1\nblend 0 1\nblend 1 1\nblend 2 2\n"
              "cull 1\ncull 2\ncull 0\ncull 0\nscissor 1\nscissor 1\nscissor 0\nstencil 1\nstencil 1\nstencil 0\nstencilfunc 3 7\nstencilfunc 3 7\n"
              "stencilfunc 0 0\nstencilfunc 7 2\nstencilop 0 1 2\nstencilop 3 4 5\nstencilop 3 4 5\nmatrixmode 1\nmatrixmode 1\nmatrixmode 0\nmatrixmode 2\nmatrixmode 0\nmatrixmode 5\nmatrixmode 1\n"
              "attrib 0 0 0\nattrib 0 1 0\nattrib 4 1 0\nattrib 4 1 0\nattrib 11 1 1\nattrib 12 0 1\nattrib 10 1 0\nscissorrect 10 20 30 40\nscissorrect 0 0 0 5\nscissorrect 5 5 5 0\npalette 1\npalette 1\n"
              "palette 0\nmaxpalette\netc1\npointsize 1\npointsize 2.5\npointsize 2.5\nalpharef 0\nalpharef 0.5\nalpharef 0.25\nalpharef 0\nalpharef 0\ncombiner 0 3\n"
              "combiner 0 3\ncombiner 1 1\ncombiner 0 0\ncombiner 1 2\ncolormask 1 0 1 0\nwrapping 1\ntex 0 -1\nwrapping 1\nwrapping 0\nfiltering 0\nfiltering 1\nfiltering 2\n"
              "filtering 3\nfiltering 4\nviewport 0 0 480 320\nscale 2 1.5\nviewport 10 20 110 220\nscale 1 1\nprojection 1 0 0 0 0 2 0 0 0 0 3 0 0.5 0.25 0 1\ntransform 0.5 0 0 0 0 0.5 0 0 0 0 1 0 10 20 0 1\ncolor 10 20 30 40\ncleardepth\nclear 255 128 0\nclear0\n"
              "begin\nend\ndaemon safe\ndaemon other\nsupports matrix_palette\nsupports EXTENDED_matrix\nsupports nope\nstop\n" },
            { "OpenGL ES 1.1 renderer: textures made, bound, updated, destroyed and copied with the game's GL calls", 409, 0x32b1e3f958a91052ull,
              "start\nimg 1 3 5 0 0 0 4\ncreatetex 1\nimg 2 8 8 1 1 3 4\ncreatetex 2\ntex 0 1\ntex 1 2\ntex 1 2\ntex 1 -1\ntex 0 -1\ntex 2 1\nimg 3 4 4 0 1 9 4\n"
              "createtex 3\nimg 4 16 16 0 2 4 4\ncompressed 4\ncreatetex 4\nerror 1280\ncreatetex 4\nerror 1281\ncreatetex 4\nerror 0\nimg 5 4 4 0 0 5 4\nnopixels 5\ncreatetex 5\n"
              "img 6 4 4 0 0 0 1\ntex 0 6\nimg 7 4 4 0 0 1 4\ntex 0 7\nchanged 1\ntex 0 1\nchanged 2\ntex 1 2\nupdatetex 2 0\nupdatetex 2 0\nupdatetex 3 0\nremoveupdate 3\n"
              "removeupdate 6\nend\nupdatetex 1 1\nupdatetex 5 1\ndestroytex 1\ndestroytex 1\ncreatetex 1\ncopypix 0 0 100 50 9\ncopypix 5 5 10 10 9\ncopypix 0 0 200 100 9\ncopypix 0 0 0 10 9\nimg 8 3 3 1 1 2 4\n"
              "createtex 8\nimg 10 16 16 0 1 3 4\nmips 10 4\ncreatetex 10\nimg 11 16 8 1 0 2 4\nmips 11 2\ncreatetex 11\nstop\n" },
            { "OpenGL ES 1.1 renderer: primitives, wireframe, vertex buffers, raster batches, lines and offscreen contexts with the game's GL calls", 368, 0x198f3040ec16154eull,
              "start\nverts 1 4\ndraw 0 6\ndraw 1 2\ndraw 3 4\ndraw 4 3\ndraw 2 0\nverts 3 5\ndraw 0 3\nverts 2 3\ndraw 0 3\nrendermode 33\n"
              "verts 1 6\ndraw 0 6\ndraw 1 2\nrendermode 32\ndraw 0 3\nrendermode 1\ncompile 0 0\ncompile 0 0\nbind 0\nverts 1 4\ndraw 0 3\nbind 9\n"
              "draw 0 3\ndelete 0\ndelete 0\ndelete 9\ndrawtexi 10 10 32 32 0 0 64 64 0 0\nflush\ndrawtexi 10 10 32 32 0 0 64 64 1 2\ncompile 1 1\nflush\ncolor 255 0 0 255\ndrawline 0 0 0 1 2 3\nfillrect 1 2 3 4\n"
              "flush\ntexmatrix 0 1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1\ntexmatrix 1 2 0 0 0 0 2 0 0 0 0 1 0 0 0 0 1\ntexmatrix 1 2 0 0 0 0 2 0 0 0 0 1 0 0 0 0 1\ncompat 64 32 1\nsetctx 1\nbegin\nclear 1 2 3\nscissorrect 1 1 4 4\nsetctx -1\ndelctx 1\nimg 1 8 4 0 0 0 4\n"
              "compatimg 1 2\nsetctx 2\nsetctx -1\nstatus 0\ncompat 16 16 3\ndelctx 2\ndelctx 3\nstop\n" },
        };
        for (const GLScenario &scenario : scenarios) {
            std::string log = RunGLScenario(scenario.ops);
            unsigned long long hash = 0xcbf29ce484222325ull;
            int lines = 0;
            for (char c : log) {
                hash = (hash ^ (unsigned char)c) * 0x100000001b3ull;
                if (c == '\n')
                    lines++;
            }
            printf("      %d GL calls and operations, hash %016llx\n", lines, hash);
            check(lines == scenario.lines && hash == scenario.hash, scenario.name);
        }
    }

    delete apk;
    printf("%s\n", failures == 0 ? "All checks passed." : "Some checks failed.");
    return failures == 0 ? 0 : 1;
}
