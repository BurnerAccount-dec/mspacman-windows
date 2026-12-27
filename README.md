# Ms. PAC-MAN for Windows

A native Windows build of Namco's Ms. PAC-MAN for Android (version 2.6.0, `com.NamcoNetworks.MsPacMan`), made by rewriting the game's native library (`libfmk.so`, the NamcoWorks engine and the game on top of it) as C++.

No game files are included. The game's assets are read directly from your own copy of the `.apk`.

This is an unofficial project. It is not made, endorsed or supported by Bandai Namco Entertainment, who own Ms. PAC-MAN.

## Layout

The source follows the namespaces of `libfmk.so`:

| Folder | Contents |
| --- | --- |
| `src/NamcoWorksApi/Types` | `nwRectT` (left, top, right, bottom), `nwPointT`, `Unicode` (UTF-8 to UTF-32, after Unicode, Inc.'s ConvertUTF.c), `String` (built on `std::string`), `StringUTF8` (one int per character holding its packed UTF-8 bytes, plus an 8-bit copy), `Array` (a `std::vector` with its own count), `HashMap` (a red-black tree; `insert` never overwrites an existing key), `SortedArray` (key and value pairs, looked up by halving once sorted), `Bits` (up to 128 flags), `Color` |
| `src/NamcoWorksApi/Streams` | `ApkManager` (indexes the `.apk` and opens entries by name), `Stream` and the streams built on it: `ZipFileStream` (a file in the `.apk`), `DiskFileStream` (a file on disk), `MemStream` (memory), `RMSStream` (a save file) |
| `src/NamcoWorks/System/Reflection` | `ClassLibrary`, `ClassDesc`, `ClassPropertyDesc`, `nwObject` (the base of reflected objects: properties, copying, serialization), `nw_property`, `nw_property_string`, `nw_property_category`, `nw_property_int`, `nw_property_resource`, `nw_property_enum`, `nw_property_bool`, `nw_property_stringUTF8`, and `ClassRegistry.cpp`: the registration of all 302 reflected classes |
| `src/NamcoWorks/System/Kernel` | `Root` (the kernel), `KernelDaemon`, `KernelModule`, `KernelProcess`, `KernelSignal` |
| `src/NamcoWorks/System/Events` | `GenericEvent`, `EventDispatcher`, `EventHandlers` (the callbacks an object makes when it is deleted) |
| `src/NamcoWorks/Grin` | The user interface: `Container` (the tree of items), `GrinItem` (an item that is shown, painted and touched), `Component`, `nwUID` (an item's ID), `WidgetEvent`, `Widget` (an on-screen element), `ElasticScroller` (its scrolling), `DynamicLayout` (placing an item from borders, an anchor and a dock), `Effects::GradientFill`, `LayeredWidget` (a widget drawn from layers, with a set for each of its states) and its `Layers` (`ColorLayer`, `ImageLayer`, `NineGridLayer`, `MomongaLayer`, `TextLayer`), `Appearance` (the look: colours, fonts and parts cut from a skin image), `Desktop` (the root widget: input, focus, modal and full screen widgets, context menus, painting and drawing widgets into textures), the input events (`TouchInputEvent`, `KeyEvent`, `TrackBallEvent`, `AccelerometerEvent`), the `Features` input interfaces, `KeyBinding`, and the standard widgets (`Standard::Window`, `Button`, `Static`, `Frame`, `SizeWidget`, `Timer`, `RichTextWidget`, `HyperLink`); `Standard::SelectableList` is declared with only what the desktop uses so far |
| `src/NamcoWorks/System/Input` | `TouchOutputEvent` |
| `src/NamcoWorks/System/Instruments` | `Profiler` |
| `src/NamcoWorks/System/Configuration` | `DeviceProfile` (screen, DPI, language and country, program arguments) |
| `src/NamcoWorks/System/Rendering` | `Renderer` (the drawing state and the batched 2D "raster" drawing; a backend does the drawing), `RenderContext`, `VertexFormat` |
| `src/NamcoWorks/Modules/RendererOpenGL11` | `DefaultRendererOpenGL11`, the OpenGL ES 1.1 backend the game draws with, and `RenderContextOGLES11Android`, its surface (the window, or an offscreen framebuffer drawing into a texture) |
| `src/NamcoWorks/Modules` | `BrowserLaunch` (opening links) and `BrowserManager` (the rate-me prompt), the kernel modules that pass these on to the Java side |
| `src/NamcoWorks/Modules/Registry` | `nwRegistry` (a module keeping named keys in one file) and `RegistryUIHelper` (ints, strings and widget layouts in its keys) |
| `src/NamcoWorks/Application` | `Page` and `DummyPage` (the full-window widgets the game shows one at a time) and `Game` (the base of the game's process: its main window and the history of pages) |
| `src/Game` | The game's own classes (outside the engine's namespaces): `App` (starting the game, a frame, touches and new window sizes), `PacManTEAPP` (the game's process), `PacManTEWindow` (its main window), `ResourcesPool` (the game's files by number, picked for the window's size), `CustomMenuPage` (the base of its pages), `CustomMenuButton`, `CustomMenuScrollableContainer` (the list the buttons are in), `CustomScrollableText`, `GradientLayer`, `LogoPage`, `InitialLoadingPage`, `TitlePage`, `MenuMainPage`, `MenuTutorialPage`, `MenuStartPage`, `MenuOptionsPage`, `MenuHelpPage`, `MenuQuitAppConfirmPage`, `MenuPausePage`, `MenuQuitGameConfirmPage`, `MenuMyProfilePage`, `MenuMyProfileHighscorePage`, `MenuMyProfileAchievementsPage`, `EULAPopupPage` (the terms), `AttractPresentationPage` (who is who, before the demo), `GamePage` (the page a game is played on), `Maze` (a maze as its file has it), `MazeWidget` (its picture), `CProgressData` (the stages), `CStageData` and `CMaze` (the maze as the game uses it), `CBridge` (where everything on the game's page is, the keys and swipes), `CGameLoop` and `CGameSettings` (the game: what comes after what, and its state), `Camera` (new: which part of a large maze is seen), `CPuckmanAI` (Ms. Pac-Man), `CGhostAI` (a monster), `CFruitAI` (the fruit), `CCoffeebreakLoop` (the scenes between stages), `CGameLayoutCommon` (the pause button, the joystick and the rest around the maze), `SoundLoader` (the sounds), `LeaderboardSpecific` (the best scores), `Achievements` and `AchievementsWidget` (counting them and telling about them), `SuspendGameData` (a game that was left, as the saved state has it), `SaveGame` (the saved state: settings and scores) and `LoadingPage`, which moves from one page to the next |
| `src/NamcoWorksApi/Threads` | `KrnThreadManager`, `Mutex`, `MutexArray`, `_nwKrnThread` |
| `src/NamcoWorksApi/Time` | `HighResTimer` |
| `src/NamcoWorksApi/Math` | `Utils` (square root, quadratic roots), `Rand` (the Mersenne Twister), `Vector2`, `Vector3`, `Vector4`, `Quaternion`, `Matrix` (16 floats with the translation in 12 to 14, and a flag for the identity), `Transform` (a matrix that also keeps its last angles), `Ray`, `Plane`, `Cubic`, `Vector2x` (16-bit fixed point) |
| `src/NamcoWorksApi` | `Split` |
| `src/NamcoWorks/System/Crypter` | `CrypterClass::DecryptByteArray` |
| `src/Mods` | New, and not from the game: the folder of a player's own changes (`ModFolder`), mazes as text (`MazeFile`), scripts in Lua (`Scripts`), the functions they can call (`GameLibrary`), what they draw (`Drawing`) and what they do to the picture, the time and the keys (`Effects`) |
| `src/zip` | The `zip_*` functions the engine layers over minizip |
| `src/NamcoWorks/System/IO` | `Paths`, `FileDescriptor` (a file by folder, name and the search path it was found in), `FileSystem` (the search paths and the files opened so far), `CRedirector` (the screen-size folders) |
| `src/NamcoWorks/System/Resources` | `ResourceManager` (the kernel module that loads files), `ResourceItem`, `ResourceData`, `ResourceManagerEvent`, and the information read from `header.bin`: `ResourceInfo`, `QualityInfo`, `ResourceProperty`, `IntResourceProperty`, `StringResourceProperty` |
| `src/NamcoWorks/System/Importers` | `DataImporter` and the importers for raw files (`RawImporter`), text (`TextImporter`, `TextResource`), images (`ImageImporter`, `ImageData`: PNG, JPEG, PVR, ETC1 and the engine's own format) fonts (`Font`, `TrueTypeFace` and its importer for `.ttf` files, `FontTtf` and its importer for `.fnt` files) and sprites (`Momonga::MomongaSprite` and its importer for `.mmg` files) |
| `src/NamcoWorks/System/Text` | `JSONValue` (reads JSON), `TextManager`, the kernel module holding the game's texts in each language, and `TextRenderer`, which lays text out and draws it with a font |
| `src/Platform` | Replacements for what the Android build got from Android itself: log output, POSIX names, the OpenGL ES 1.1 functions (`GLES11`), Windows versions of the calls the engine made into its Java side (`JavaBridge`), the sound (`AudioMixer`, which adds up what plays, and `AudioDevice`, which sends it to the speakers), and the program itself with its window and OpenGL context (`Main`) |
| `tools` | `apktest`, which checks the rewritten parts against a real `.apk`, `starttest`, which starts the game and checks it up to its main menu, the options and saving them, the pages before a game, every stage's maze, Ms. Pac-Man playing three stages, the monsters, the fruits, the scenes, the sounds (without being heard), the controls, pausing, the help page, the terms, the achievements, the demo, going on with a game that was left and the question before leaving, and `GLRecorder`, a stand-in OpenGL driver that logs the renderer's calls for those checks. `modtest` checks the players' own mazes, stages and scripts |
| `examples/mods` | A mod for playing, to copy next to the program: four stages, one of them twice as wide and one twice as high as usual, and a script with a small map |
| `examples/madness` | A mad version of the game that is not meant to be won. Its scripts use every function and event there is |
| `docs` | `MODDING.md`: how to make mazes, stages and scripts |

Comments give the address of each rewritten function in the library (Ghidra addresses, image base `0x100000`).

## Third-party code

- zlib 1.2.6 and its minizip: the versions built into `libfmk.so`. CMake downloads them.
- libpng 1.2.35 and IJG libjpeg 6a, the versions built into `libfmk.so` (libjpeg configured as the game had it, by `cmake/jconfig.h`). CMake downloads them.
- FreeType 2.4.9, the version built into `libfmk.so`, with its default options and modules. CMake downloads it.
- Lua 5.4.7, for scripts, downloaded by CMake. Copyright (C) 1994-2024 Lua.org, PUC-Rio, under the MIT License: permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions: the above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software. The Software is provided "as is", without warranty of any kind, express or implied, including but not limited to the warranties of merchantability, fitness for a particular purpose and noninfringement. In no event shall the authors or copyright holders be liable for any claim, damages or other liability, whether in an action of contract, tort or otherwise, arising from, out of or in connection with the Software or the use or other dealings in the Software.
- stb_vorbis 1.22 by Sean Barrett, in the public domain, for the music of the scenes, in `third_party`. (The game plays its sounds with FMOD.)
- TinyXML 2.5.3, the version built into `libfmk.so`, without STL as the game has it. CMake downloads it from SourceForge; `-DTINYXML_URL=` can name a copy of `tinyxml_2_5_3.zip` on disk instead (its SHA-256 is checked either way). The game's copy treats an attribute given twice as an error (the rest of the text is not read), where the released 2.5.3 keeps the later value; CMake compiles the parser from a copy with that one block changed to the game's.

This software is based in part on the work of the Independent JPEG Group. Portions of this software are copyright © 2012 The FreeType Project (www.freetype.org). All rights reserved.

## Unused functions

Functions the game contains but never calls are rewritten too, as they are in the game. `StringUTF8::Trim` is one: it keeps the character after the last leading space onwards, so text without a leading space loses its first character, and its result is one character longer than the characters it copies. `Paths::HasExtension` splits the path where it should split the list of extensions, and `FileSystem::GetRealPath` never ends on a `..` without a separator two characters before it. `DefaultRendererOpenGL11::FillRect` draws the white texture as 8x8 where the `Renderer::FillRect` the game uses draws it as 4x4, and `DefaultRendererOpenGL11::SetTextureMatrix` (not a virtual, as its matrix is not `const`) loads the matrix into whichever GL matrix is current. `MomongaSprite::LoadAnims`, the loader for an older binary sprite format, and `MakeDefaultModuleFrameAnim`, which makes a sprite of a whole image, are never called either.

## Behaviour kept from the game

- `Utils::SolveEq2` multiplies both roots by the first coefficient instead of dividing them by twice it, so it only gives the right roots when that coefficient is 1.
- `Rand` is the 1997 Mersenne Twister: it is seeded with 4357 the first time a number is asked for, and each value is a 32-bit draw scaled to [0, 1).
- `nw_property_int_hexa` writes `0x1F` style text but reads it back with `String::ToInt`, which gives 0 for it.
- `nw_property_check` is not invalidated when it changes, and anything other than `T` reads as false.
- `nw_property_list` takes -1 for a name not in its list and then shows `error`; `SetValues` adds to the values it already has.
- `nw_property_object` forgets its object on empty text without deleting it, and deletes it on empty buffer data even when it does not own it.
- `nw_property_int_array` grows to fit buffer data but never shrinks; `nw_property_string_array` cannot be set from text.
- `nw_property_string_list` keeps `...` for an empty list and its items each end with `;`. `AddItem` skips an item found anywhere in the text, so `on` is not added after `one`.
- `Matrix` keeps a flag for the identity, and most functions skip their maths when it is set. `FromAxisAngle` starts from the identity and leaves the flag set, so the rotation it writes is ignored by `Multiply` and the transforms.
- `Matrix::SetScaling` multiplies the scaling already there rather than replacing it, `SetFrustum` puts 1 in the last value (OpenGL's frustum has 0 there), and `Compare` only looks at the first 15 values.
- `Matrix::GetUp` and `GetRight` return the Z axis for the identity, as `GetDirection` does.
- `Matrix::Interpolate` works out the rotation between the two matrices and then resets the result to the identity, so only the position is interpolated.
- `Matrix(const double *)` writes every value to the first element, so only the last one is kept.
- `Matrix::operator*(Vector3)` divides by the matrix's last value, not by the transformed point's w; `TransformPoint` divides by w.
- `Quaternion::Normalise` divides by the squared length, and only when it differs from 1 by more than 0.00001. `Quaternion::Slerp` can change both quaternions passed to it.
- `Vector3::Rand` normalises a point in a cube, so its directions are not evenly spread.
- `Transform::SetAngleY` and `SetAngleZ` rebuild the rotation from the angles stored last, and only `SetAngleX` takes the scaling out first. `Transform::RemoveScaling` measures the scaling on rows but divides the columns.
- `Vector2x` stores values times 1024 in 16 bits, so anything outside about -32 to 32 wraps round.

The maths uses `std::fma` wherever the game's arm64 build fuses a multiply and an add, so results round the same way. `apktest` compares several results with the bit patterns the game's own code gives for the same inputs.

- `Renderer::EnableMatrixPalette` returns true when nothing changed, the opposite of the other state setters.
- `RenderContext::RGBA565D16S8` has no stencil bits, the same as `RGBA565D16`.
- `DefaultRendererOpenGL11::Clear` sets the clear colour and the viewport but never calls `glClear`; the game draws over the whole screen each frame instead. `ClearDepth` does clear the depth buffer.
- `SetBlendFunc` picks the GL factors from the source alone; 1 turns blending off.
- `SetMatrixMode` only reaches GL for the modelview (0) and projection (1) matrices and returns false for the others.
- `SetTextureCombiner` 0 sets up a modulating combiner without switching the texture unit to it; 1 is a dot product of the vertex colour and the texture; 3 replaces.
- `SetStencilFunc` uses the mask `0x80000001`, and `EnableStencil` sets the stencil mask to `0xffff` each time it turns stenciling on.
- `DrawLine` leaves its two vertices' normals as they were allocated.
- `CreateTexture` uploads an image whose size is not a power of 2 into the top left corner of a power-of-2 texture of uninitialised memory. `CopyPixelsToTexture` does not free the old pixel buffer of an image it grows.
- `RenderContextOGLES11Android::CreateFrameBuffer` returns its names even when the framebuffer is not complete (both are then 0), so `CreateCompatibleContext` never fails. Destroying an offscreen context without names deletes the main framebuffer's names, which are 0.
- `GetMaxPaletteMatrices` checks for `OES_extended_matrix_palette` but does not use the answer.

Changes from the game:

- `nw_property_string_array::ToString` on an empty array reads before the start of the array in the game; it gives empty text here.
- `nw_property_vector2::FromString` and `nw_property_vector3::FromString` leave numbers missing from the text as uninitialised values in the game; they are 0 here.
- `Renderer::SetColorMask`, `SetScissorRect` and `CopyPixelsToTexture`, and the backend's versions of them, return whatever is left in the return register in the game; they return 0 here.
- `DefaultRendererOpenGL11::CreateTexture` passes whatever is in a register as the minifying filter when an image's "Min Filtering" is above 5; it passes 0 here, which GL refuses, leaving the texture's filter as it was.
- Without the matrix palette in the driver, `GetMaxPaletteMatrices` returns what was on the stack in the game; it returns 0 here.
- Each log message is one line, as each was one logcat entry on Android.
- `TextPackLoad` writes to address 0 when a text has no closing `";` before the end of the file; it stops the program with `abort()` here.
- `TextRenderer::CSubtextArrayTypedBuffer::IsLB` and `GetObjAt` read an uninitialised pointer for a place past the last block; they give 2 and no block here. The line parsers' fields the game leaves uninitialised start at 0.
- `MomongaSprite::LoadMMG` gives TinyXML the file's text without a terminating zero, so the parser carries on into whatever memory follows it; the text ends with a zero here.
- `GetAttributeInt` returns what was on the stack for an attribute the element does not have, and the animation count is likewise unset when the last animation has no `index`; both are 0 here.

## Reflection

The engine creates its modules, processes, pages and widgets by class name. At start-up every reflected class is registered with its name, a factory and up to seven base classes given by name; a class's ID is its position in that list, and a base class registered later is linked up when it arrives. `ClassRegistry.cpp` registers all 302 classes in the game's own order, so every ID matches. Classes not rewritten yet are registered too, with their factory left out until they are.

One link never forms, in the game as here: `TrueTypeFace` gives its base class as `Resources::ResourceData`, while the class is registered as `ResourceData`.

## Kernel

`Root` runs the engine. It loads modules (the engine's services) and processes (the programs, such as the game) by class name, and every frame, at most once per tick interval, it:

1. paints the user interface through the renderer module,
2. makes the events broadcast during the frame before readable (and deletes the ones before those),
3. ticks the user interface, the modules and the processes (paused ones are skipped),
4. runs the property invalidations that were held back during the frame,
5. ends the frame in the renderer, and deletes the processes that asked to be killed.

Each event belongs to the process that was running when it was made, and processes only see their own events and those made outside any process. Events are only queued while the thread manager module (`KrnThreadManager`) is loaded, as it holds the dispatcher's mutex. The profiler module, when it is loaded, times each frame's paint and update and prints the results every 10 seconds.

A reflected object (`nwObject`) holds its properties as members; its class records each property's byte offset within the object, and finds the property at that offset. Objects can be compared, copied and written to and read from a stream through their properties.

`Grin::Widget` is the widget the kernel paints, updates and shows.

Two things in the kernel behave as in the game and are worth knowing: a killed process leaves an empty slot in the list of running processes, which `KillProcesses` (used when shutting down) does not skip; and `Shutdown` deletes the class library without clearing its instance pointer.

## User interface items

The user interface (Grin) is a tree of items. An item has either a parent, in whose children it is kept, or an owner, in whose owned items it is kept; giving it one takes away the other. Every frame an item updates itself, then its enabled children and owned items, in the process it belongs to; an item marked destroyed is deleted by the next update of its parent or owner instead. Deleting an item deletes its children and owned items, from the last, after telling its delete handlers. Painting, touches and the accelerometer go down the children that are `GrinItem`s, in the order they are kept (a `GrinItem` offers a touch to its first child first).

Each item has an ID (`nwUID`), made from the name it was created with (or its caption, or its class name) by `String::FormatID`, so "Main Menu" becomes `ID_MAIN_MENU`. An ID another child of the same parent already has gets a number after it, counting up from the number of children plus one. Items, with their children, are saved and read back as reflected objects; a part a widget made for itself is left out.

- An item that its `OnPrePaint` hides is not painted that time, but it is shown again for the next.
- `MoveBefore` puts the item one place before where the other item ends up (at the start when that is first), and `MoveToBack` puts it before the first child that is not a `Component`, or first of all when every child is one.
- Every ID set is added to a list of all the IDs, which an item's identifier is a position in. Renaming an item leaves its old ID in the list; deleting an item takes out the first entry with its current ID, whichever item that was for.
- Adding a delete handler the list already has keeps the list's and drops the one given without deleting it; removing one deletes both.
- `DoAccelerometerEvent` gives false whenever no child takes the event, whatever the item's own `OnAccelerometer` gives.
- `Component`s are created with the name "Container" and become children of the desktop.
- `nwUID::Equals` with no text against an empty ID reads through the null pointer, as in the game.

## Widgets

A widget is placed in its parent's client area (its own client area lies inside its client offsets), and paints its background, itself, then (clipped to its client area) its children, the always on top ones last, then its scroll bar and its owned items. Its colour multiplies everything painted under it, and a gradient fill shades it. Touches go to its owned items first, then, made relative to its client area, to its children from the front, then to the widget itself. It scrolls inside its parent with an elastic scroller (dragged, thrown, bounced back or sent to a target), and a dynamic layout can place it, or a layer, in its parent from borders (in pixels or percent), a size in percent, an anchor and a dock. `apktest` runs a script of these on a stand-in desktop and appearance and compares the log with the game's.

- An owned widget with no parent finds no area to scroll in and reads through a null pointer whenever it is moved or updated, as in the game (which only owns components).
- A dynamic layout's resize callback stays on the old parent when its widget moves to another one; the old parent then calls it after the layout is deleted, as in the game.
- A dynamic layout only places its item when it is dirty, so a parent's resizing alone changes nothing.
- A widget that is disabled keeps the focus; one that is enabled again loses it.
- Only a touch down or a held touch must be inside a widget; moves and scrolling touches reach it wherever they are.
- `OnPrePaint` asks the renderer, and the scroll bar asks the scroller, whether it is a `Window`; neither ever is, and the answer is not used.
- No horizontal scroll bar is drawn. The vertical one fades out with an appearance that hides scroll bars.
- Scrolling to a target only moves vertically; bouncing back with no elasticity takes a step count that saturates and wraps in 32 bits.
- `Widget::GetDescription` is the class name, with or without a caption. `SetColor` does not invalidate the colour property.
- The scroller's target and bounce-back members, which the game's constructor leaves unset until they are first used, start at 0.

## Layers and layered widgets

A layered widget paints itself as a widget, then the layers of its current state: text layers in the widget's text colour, the others in its background colour, each multiplied by the layer's own colour. A colour layer fills its rectangle. An image layer draws a part of an image scaled to fit, scaled keeping its aspect inside or cropped, or repeated. A nine-grid layer draws a frame from nine parts of an image: the corners at their size, the edges and middle stretched or repeated. A Momonga layer draws a sprite's animation, frame or module (a module stretched to the layer). A text layer writes its text, or its widget's caption, and can fit its width or height to the text. A state either has layers of its own or uses another's, and can move on to another state after a time. `apktest` runs a script of these on a stand-in desktop and compares the log with the game's; painting is compared with the game's own code on its arm64 build.

- Giving a widget its states again adds the new redirections after the ones it has but reads them from the start, so its states take the earlier ones' redirections.
- `InitStateLayers` with a count makes every state use the default state's layers. Setting the states makes the caption the widget's description ("LayeredWidget" while the widget is being made) and adds the properties again.
- A state whose time is up moves on when the widget is updated; the layers updated that time are the old state's.
- `DeleteLayer` and `RemoveAllLayers` take layers out without deleting them, and `GetLayer` takes a negative index. `ComputeLayersBound` reads every state's own layers, so a widget with a state that uses another's reads through a null pointer there.
- A nine-grid offset of -1 mirrors the other side. The scaled corners and edges are rounded up, the stretched middle is not, and repeated parts are not scaled. The layer's own size is used, not the size it is painted at; with no image name nothing is drawn, and its `__Paint` only sets the texture, and only when there is no name.
- An image layer with a source size of 0 takes the image's at its next paint. With a size of 0 to keep the aspect of, the scale is taken from the height.
- A Momonga animation that does not loop stops one frame past its end, and that frame is read when it is painted. A module is stretched to the layer; the layer's scale is set only after the module is drawn.
- A text layer is written with its space width as the letter spacing and its letter spacing as the horizontal scale, and measured with its space width as the horizontal scale.

## Appearance

An appearance holds the user interface's colours (standard, list, selection and disabled), 14 font slots, and the parts cut from its skin image as nine-grid layers: backgrounds, glows, frames, icons, the menu arrow, the round dot and the loading wheel. Each part is drawn by setting the layer's layout and painting it; parts the base class has no layer for draw nothing. `apktest` checks the colours, fonts and layers against the game's; the drawing is compared with the game's own code on its arm64 build.

- Backgrounds, glows, frames, the desktop, the round dot and the loading wheel take their rectangle by its corners; the generic background, the menu arrow and the lock and hidden icons (always 14 by 14) take a position and a size.
- The widget background's top and bottom borders are never set to repeat: the window background's are set a second time instead.
- The plus and minus icons and the round dot that is on have no layer in the base appearance: the icons are drawn with fills (a faint square, then the line or cross at three times the faint alpha), the dot not at all.
- `DrawText` with no style draws in the text renderer's own colour (blue), not the renderer's; with a shadow or an outline style, the text itself is drawn in the last shadow or outline colour.
- The transparency checkerboard is drawn in 512 by 512 tiles with its texture scaled by the factor times 512 over the image's size, rounded up. The loading wheel turns once every 100 steps, backwards for negative steps.
- `GetFont` gives the first font for an empty slot, and neither it nor `InitFont` checks the index.


## Desktop

The desktop is the root of the user interface. Each update it reads the touch events (in screen pixels, the raster scale undone), the keys, the trackball and the accelerometer; keeps each finger's last 32 events; turns touches into the widgets' presses, drags, flicks, long presses, double taps and their leaving and entering; scrolls the nearest scrolling parents of what the first finger pressed; moves the focus on Tab; and blinks the text cursor with a 400 ms timer. It paints a grey to white gradient (or a wallpaper), the widgets, the context menus and the text cursor, and draws the widgets asked for into textures before painting. `apktest` runs a script of touches, gestures, input events, keys, modal and full screen widgets, system areas, context menus and the timer against the game's results; the same calls were compared with the game's own code on its arm64 build over 200 random runs.

- A press within 300 ms and 9 pixels of the last is a double tap; one held for a second sends the pressed widget a long press. A first finger's move of under 6 pixels is dropped.
- A finger let go flicks the scrolling parents at the averaged drag speed (only the up and down speed takes the drag's direction), in the direction first moved by more than a pixel, and bounces back a parent scrolled past its end. A finger let go outside the widget it pressed makes it lose the touch.
- Other fingers only reach widgets that take multi-touch; the desktop logs the touches it skips.
- The desktop takes key input as a feature, but no key ever reaches it: it has two bases, so the cast to the interface fails. `GetKeyState` always says no key is held, so only key events (Tab) do anything.
- Setting a second widget full screen while one is shrinks the new one (and its parents) by what the old one grew, as the game does.
- Removing a modal widget that is not the last moves the ones after it down, taking one off the end for each.
- `SetKeyState`, `GetNonSystemArea`, the system areas and the trackball and accelerometer interfaces are never used by the game; they are kept, and work as the game's do. The desktop windows menu (`ID_DESKTOP_WINDOWS`), which activates the window an item stands for, is kept too.
- When the GL context is lost, every widget drawn into a texture loses its picture and is queued to be drawn again.
- Members the game's constructor leaves unset (the scroll direction lock, the pressed and released keys) start at 0.

## Standard widgets

The standard widgets are the library's ready-made controls. A window draws a background, a title bar with its caption (cut with "..." to fit) and a hide button, a menu button, and a shadow, from its layers when it has them or from the appearance; its flags give it handles for moving and resizing it. A button has nine states (idle, disabled, focused and the moves between them): a press shows idle-to-focused, letting go moves on through focused-to-activated to activated-to-idle, which releases the button. A label (`Static`) draws its caption layer in the text colour over the whole widget; a frame is the appearance's frame, 5 pixels larger all round. `apktest` checks them against the game's results; they were also compared with the game's own code on its arm64 build, painting included, over 120 random runs.

- Releasing a button broadcasts that it was selected (with its ID), runs its default action (opening its context menu) and its handlers; losing the touch takes it back to idle and broadcasts the loss. Closing a window broadcasts the code given (9000), and hides it when it is modal.
- A button's states from the second on show copies of the first state's layers, coloured for the state and captioned with its name. A button made without layers has only the first state's layers.
- A window's hide button closes it (code 0) when it is modal, and hides it otherwise; the menu button is the back button. A window is in front when it is modal, or (with no modal widget) the last window among its parent's children and shown.
- The move and resize handles are owned by the window, not its children, so updating a window that has them reads through a null pointer (see owned widgets under Widgets), as in the game.
- A key binding (a button's shortcut) is kept and written out ("A+SPC") but never checked. The label's autosize and angle properties are never read.

## Rich text

The rich text widget shows text with markup, read as XML: `<font name="..." zoom="..." color="AARRGGBB">` sets the font, scale and colour of the text after it (closing the tag changes nothing back; `<fd/>` goes back to the defaults), `<image name="..."/>` places an image (with `verticalAlign`, `scalex`, `scaley`, `zoomReference="font"` and `wrapping="singleLine"`), and `<hyperlink address="...">` makes the text in it a link. A backslash followed by `n` is a line break. The text renderer lays the pieces out in the widget with its alignment; each run of one piece on one line becomes a region, painted in the piece's own font and colour (or the widget's custom colour), and each run of linked text becomes a `HyperLink` child, which broadcasts a selected event when it is let go of; the rich text widget then opens the link. `apktest` checks them against the game's results; they were also compared with the game's own code on its arm64 build, painting and images included, over 60 random runs of generated markup.

- The text is wrapped in `<richtexthdr>`...`<richtexthdr/>`, so the document is never closed; what TinyXML read before it gave up is kept. A tag that is not closed, a stray `<` or an attribute given twice ends the text there.
- The default text properties have no font of their own (the game never sets one), so text before the first `<font name=...>`, after `<fd/>`, or in a font that was not found, has none, and laying it out reads through a null pointer, as in the game.
- A text whose first piece is a single line break makes the layout loop forever, as in the game.
- An image that is not found is left out; a linked image makes no hyperlink. A colour that is not hexadecimal is 0 here (the game's is whatever was on its stack).
- A linked run's hyperlink has the run's characters taken from the piece without its last character. Recording the run being gathered twice records it twice.
- Building or resizing deletes the hyperlinks and lays everything out again; the widget's own font (`SetFont`) cannot be changed.
- The browser module's rate-me link is another game's store page, as in the game.

## Pages and the game process

The game's process is a `Game`: it has a main window and shows one page at a time on it. Setting a page hands it to the loading page, which on its next update puts the new page on screen (in the page history), hides and unloads the old one, and deletes the pages waiting to be deleted; going back restores an earlier page from the history and queues the later ones for deletion. A page with no children draws the appearance's background and its caption. `apktest` checks them against the game's results; they were also compared with the game's own code on its arm64 build, painting and the main window made full screen on the desktop included.

- The loading page would unload the old page's resources and load the new one's a frame at a time, but it is always given none, so the next update moves straight to the new page.
- Going back to a page by the page itself or by its description only looks at the page before the one on screen; with any other, the game loops forever. Going back by kind works through the whole history.
- The base `Game`'s main window is made movable and resizable, and updating it then reads through a null pointer (see owned widgets under Widgets); the game's own process makes its own window. Stopping the base process deletes the window but leaves it registered with the process, and starting it again uses the deleted window.
- The registry module is never loaded by the game, so the main window's layout and the pages' saved trees are neither read nor written. Its keys are memory streams saved to `reg` in the download folder.

## Files and resources

Files are found through a list of search paths, tried in order:

1. the internal folder (where the game keeps its saves),
2. `assets` in the `.apk`,
3. the folders for the screen size, when they exist in the internal folder,
4. `generic` in the internal folder, then `generic` in the `.apk`,
5. `framework_critical` and `framework_editor` in the `.apk`.

A file is found in the `.apk` when its search path starts with `assets`, and on disk otherwise. The `.apk` has no entries for folders, so a folder in it is never found.

The resource manager loads a file by handing it to each importer class in turn until one takes the file's type. The first file it loads, while starting, is `header.bin`: for each image it gives properties by quality. Images are kept with their rows from the bottom up, in 4 bytes a pixel, or 3 for files without alpha. Their texture settings (mipmaps and filtering) come from `header.bin`. The importers for models and sprites are not rewritten yet, so files of those types are found but not loaded.

A resource that is unloaded waits in a queue and is deleted in a later frame, from the sixth frame after the application resumes.

## OpenGL

The game draws with OpenGL ES 1.1. Every GL call `DefaultRendererOpenGL11` makes is kept as it is, in the same order and with the same values; `src/Platform/GLES11` points them at the desktop OpenGL driver, whose compatibility profile has all of them. The framebuffer and mipmap functions, which are OES extensions on Android, are taken under their desktop names (core, `EXT` or `ARB`). The matrix palette (`OES_matrix_palette`) is missing from most desktop drivers; its two array functions then do nothing, and only the 3D world's skinned meshes use them.

Desktop drivers do not list ETC1 among their compressed formats, so `IsETC1Supported` is false and ETC1 images are decoded when they are loaded, as the game does on Android devices without ETC1.

`apktest` runs a set of renderer operations against `tools/GLRecorder`, which logs each GL call, and compares the logs with the calls the game's own renderer makes for the same operations.

## Fonts

The game's text is drawn with TrueType fonts. A `.fnt` file names the faces of a font, in order, then its style and size: the first face that has a character draws it, and the first face's U+FFFD stands in when none does. The menus' fonts list Press Start 2P first, then the Droid fonts for Arabic, Armenian, Ethiopic, Georgian, Hebrew, Thai and the CJK fallback.

FreeType renders each character the first time it is asked for, into 512x512 alpha textures that are filled a row at a time from the bottom; a row is about 1.1 times the height of the glyph that started it. FreeType 2.4.9 is the same version as the game's, so the glyphs are the same pixels: `apktest` compares a font's metrics, glyphs and textures with the game's own code.

- A `.fnt` file is read up to its size line; the letter spacing on the line after it is never read, so it is 0. The last byte of the file is never read either.
- Bold and italic are made by FreeType only when the face is not already bold or italic. A glyph made bold or italic is loaded without the font's load flags.
- The space size is the width of the space glyph's outline, which is 0 for most faces.
- `GetKerningPair` gives FreeType's kerning only when both characters come from the same face and the face has kerning; otherwise it gives the letter spacing, or 0 when either character is 0.
- `ExtendedHeight` means to round 1.1 times the height, but its rounding takes the remainder of a division by 0, which is never a number, so it always truncates.
- `FontTtf::SetSize` deletes the glyphs with their blocks, which the glyph pages still hold. `FontTtf::Load` calls it before the font has any.
- A deleted `FontTtf` stays in the list of loaded fonts.
- `FontTtf::GetCharacterMetrics` returns the glyph's height, which the game leaves in its return register; `Font::DrawCharacter` and `Font::GetCharacterMetrics` return 0 here, where the game leaves other values.

## Sprites

The game's images are drawn through sprites made in the Momonga editor (`.mmg`): XML read with TinyXML naming an image and listing its modules (rectangles of the image), frames (modules placed together, or other frames, "hyperframes") and animations (frames with an offset, a time and flips). The image is loaded through the resource manager from the sprite's folder. `apktest` reads all 250 sprites in the `.apk` and compares them with the game's own loader.

- The module, frame and animation counts are one more than the `index` of the last of each; entries are filled in the order the elements come, whatever their `index`.
- Every animation frame attribute is read into one shared value, so a missing one repeats the value read before it.
- A frame's modules are moved so the leftmost and topmost start at 0, the frame keeping how far they were moved as its position; its size is then worked out from its modules, following hyperframes. A frame without modules is 0 by 0.
- `flipX`, `flipY` and `hyperframe` are set only by exactly `True`; an element missing one of them, or a `description`, stops the game.
- A frame is drawn from its last module to its first. When it is drawn scaled, each module's size is rounded up and its position truncated.
- `PaintFrame` with ten numbers drops the flips it is given, and `PaintFrame` with a frame name does not check the name was found.
- `GetFrameModuleOffsetY` never returns for a hyperframe entry. `GetAnimFrameFromTick` gives the first frame ending at or after the tick, and 0 past the end.
- Animation frame times of 255 in the binary format (`LoadAnims`) become 0; that format keeps no names.

## Texts

`TextManager` reads a language's text pack, `generic/texts/Texts` followed by the language (`EN`, `DE`, `ES`, `FR`, `IT`, `JP`, `PT-BR`), through the resource manager. Each entry is `"KEY" = "text";`, over one line or several. The pack's `Info` file lists, for some keys, special words such as `$APP_VERSION_NAME$` and the character positions where their values go. The game sets those values, and `GetString` inserts them. `apktest` reads every language and compares the texts with the game's own code.

- A key is read up to its first space, and the character before that is dropped as its closing quote.
- A text over several lines keeps each line's own ending (a carriage return in these files), and its closing quote becomes a new line. A `\n` written in the text stays as those two characters.
- A key the pack lacks gives a text of the key's own name, kept for the next time.
- Each special word goes in at its position moved on by the length of the words before it. A word stays empty until the game gives it a value, and each call to `GetString` makes the text again, replacing the one made last time.
- A sorted list is marked unsorted when a value is replaced, though no key changed, and is then searched one entry at a time.
- `LoadDefaultLanguage` reads the special words even when the pack is missing. An `Info` file of 3 bytes (only the UTF-8 byte order mark) counts as missing.
- `ReloadCurrentLanguage(0)` unloads the texts and both files without loading them again; any other value loads the default language on top of what is loaded.
- The module's `Start` loads nothing: the game's own process asks for its language.
- The constructor taking a prefix and a language does not make the object the module instance.

## Text layout

`TextRenderer` lays text out in a rectangle and draws it with a font, a line at a time: each line is measured, aligned, then drawn whole, or character by character for the rich text widgets' blocks of text and images. `apktest` lays out a set of texts with a made-up font and compares the results with the game's own layout code.

- A line breaks at a space or zero width space before the character that no longer fits, and the spaces are skipped at the start of the next line. A word longer than the line is broken after its last character that fits. A new line character ends a line.
- A line is as tall as its characters reach above and below the baseline. Right and centre alignment use its width without its last letter spacing and kerning. Vertical centring never moves the text above the rectangle's top.
- Kerning is only between characters of the same block, scaled by the renderer's x scale.
- With an `_tRMInfo`, a line that leaves no room under it for another line of the font is cut where "..." still fits (with the room the caller asked to keep), "..." is drawn after it, and nothing more is drawn.
- A line is drawn only while the text's rectangle is not above the renderer's clip; once the rectangle is below it, nothing more is drawn.
- A gradient over each line starts at x 0, not at the rectangle's left.
- `GetRestrictedMetrics` puts every character at its line's start, so the box it gives is as wide as the widest character, not the widest line.
- `ModifyStringToFit` ends a text that does not fit with "..." from its last character that still leaves room for it, no earlier than 3 characters from the end; a text shorter than 3 characters becomes as many dots as it had characters.
- `DrawStringLite` centres or right aligns by the length of the whole text, not just the characters it draws. `DrawString` with a `String` drops the `_tRMInfo`.
- An image block can be scaled to the line's font height and placed on the baseline, at the bottom, in the centre or at the top of the line.
- `GetRestrictedMetrics` with an empty `StringUTF8` reads its characters through a null pointer, as in the game.

## Encrypted files

Some of the game's files are encrypted: each byte is rotated left by 3 bits, and the file starts with the encrypted marker `alumoc`. When a `ZipFileStream` or `DiskFileStream` opens a file, it checks for the marker, skips it and decrypts as it reads, so `Size()` and the data exclude the marker. `assets/framework_critical/resolutions` is one such file.

## Mazes

- `assets/generic/progress_info` has a JSON file for each difficulty with the stages: the maze of each, its fruit and so on. After the last one in the list, stage 37, the mazes go round from stage 22. Stages 132 to 134 have mazes of their own, as in the arcade game, and so has the first stage, hidden.
- `assets/generic/mazes` has the mazes, as XML: the names of the tiles, a grid of 28x31 cells with a tile each, the objects in the cells (pellets, the characters' first places, where they are slower), and the colours. The sprite of the tiles is drawn in plain colours that each maze replaces with its own, and with others for when it blinks.
- The game runs in steps of 8.4 (original), 10.4 (normal) or 11.7 milliseconds (easy), however long the frames are. A pattern of 32 bits says in which steps Ms. Pac-Man moves an eighth of a cell; the stage's difficulty picks the patterns, and there are others for while a power pellet or a fast pellet works. After a pellet she waits for 2 steps, after a power pellet for 7.
- She can turn half a cell before or after the middle of a crossing, and then moves both ways at once until she is in the middle of the new road. In a tunnel she can only turn round.
- The monsters rest and chase by turns, and turn round at each change. Resting, each goes to one of the big pellets' places, picked by chance for each life. Chasing, Blinky goes to where she is, Pinky to four cells ahead of her, Inky to where a line from Blinky to two cells ahead of her ends when it is made twice as long, and Clyde to her too, but back to his resting place when he is within eight cells. At each crossing they take the way that is nearest to that place as the crow flies.
- With few pellets left Blinky gets faster, twice. In the tunnels the monsters are slower. With a big pellet they are blue for 7.6 seconds in the first stage and less in later ones, and take any way. In the last stages they only turn round.
- The first to leave the nest after Blinky is Pinky. Inky and Clyde wait until enough pellets are eaten, or until she has not eaten any for some 12 seconds.
- A fruit comes after 70 and after 170 pellets: in by one end of a tunnel, once around the nest and out by an end of a tunnel, each picked by chance. The first seven stages have a fruit each, worth 100 to 5000 points; later any of the seven comes. The fruits of the stages so far are shown below the maze.
- After stages 2, 5, 9, 13 and 17 comes a scene: "They meet", "The chase", and "Junior" three times. Back (Esc) ends it.
- The siren gets faster after each fifth of the pellets, up to four times.
- For the game a maze is turned into a map of walls, roads and pellets, laid out as the arcade machine's memory: by columns from the right, with room around it for the tunnels.

## Save files

`RMSStream` keeps save files in the game's internal folder. On Android that was the app's private files folder; on Windows it is `%APPDATA%\com.NamcoNetworks.MsPacMan\files`.

The game's own is `pacman.sav`: a version number, then the settings, scores and progress in one block, laid out as in the original's. It is written when the game ends and when its window is minimized. Deleting it brings the first settings back, as does a file that is cut short or of another version. (Files of the original's older versions are not converted yet.) The best scores are in `mspacman3.sav`: 50 for each difficulty, laid out as in the original's file. A game's score goes in when it is over, not when it is left before. The achievements are in `mspacmana01.sav`: how often each was done. With mods the game has files of its own, `mods.sav`, `mods_scores.sav` and `mods_achievements.sav`. `starttest` and `modtest` use others and remove them.

The rest of the app's Android folder is mirrored next to it in `%APPDATA%\com.NamcoNetworks.MsPacMan`:

- `shared_prefs\MsPacManPrefs.xml`: settings and scores of older versions of the game, which it reads (through its "recovery" preference manager) to carry them over. The file is in Android's own format, so the one from an Android device can be copied in.
- `android_id`: the device ID the game asks Android for (`Settings.Secure.ANDROID_ID`), 16 hex digits made on first start.

## Calls into Java

The Android build called into its Java side for some things. `src/Platform/JavaBridge.cpp` has a Windows version of every one of them, doing what the Java method did:

- Links open in the browser; `market://` links open the same page of the Play Store website. E-mail links open a new mail.
- The device name is the PC's maker and model; the screen orientation is landscape.
- Keeping the screen on while playing uses Windows' own setting for it.
- The rate-me prompt (switched off in this build of the game) is a message box: Yes rates now, No asks later, Cancel never asks again.
- Vibration does nothing, as a PC has no vibrator.

Where the Java method did nothing, or is missing from the `.apk` altogether (Facebook, Twitter, the in-app purchase manager, `JInitMsaLib`, `JPopInstallQuestion`), the Windows version does nothing too. Functions that were already empty in `libfmk.so` are kept as they are.

## Download

The releases have the program itself, built from the source here, so that it can be played without building it. You need your own copy of the game's `.apk`, version 2.6.0.

## Mods

Not part of the original: mazes, stages and scripts of your own, as text files in a folder `mods` next to the program. Without the folder the game is exactly as before.

New in 1.0.2:

- Mazes up to three times as wide and three times as high as the game's own (84 columns, 93 rows). The view scrolls after Ms. Pac-Man, pixel by pixel of the maze, and stops at the edges. Monsters outside of the view come back into it. The example has a map with the dots, the bonus item and what the monsters do.
- The arrows that show how to swipe are there again for a while after the window's size has changed.
- Bonus items that appear above the monsters' nest, make the dots they pass fat (which sound lower when she eats them), and take a power pellet with them, for stages that ask for it (`FRUIT_FROM_NEST`).
- Scripts reach everything in the game: 66 functions and 27 events, for its values, walls, monsters' ways, keys and touches, drawing, pictures and sounds of your own, and values that are kept from one game to the next.

- **Mazes** are JSON files with 31 rows of 28 characters, `#` for a wall and `.` for a dot. The shapes of the walls are worked out by the game. Tunnels can be at the sides, the top and the bottom.
- **`stages.json`** says which maze, fruit, difficulty and scene each stage has, and how many there are.
- **Scripts** in Lua are told about dots, monsters, fruits, lives and stages, and can change points, dots, monsters and fruits, the speed, the keys, how the characters look, and the picture of the maze itself.

Copy `examples/mods` next to the program to try it. `examples/madness` can be copied there instead: its picture moves and changes colours all the time, which `PICTURE` near the top of `madness.lua` turns off. [docs/MODDING.md](docs/MODDING.md) describes everything.

## Building

Requires Visual Studio (x64 Native Tools Command Prompt) and CMake.

```
cmake -S . -B build
cmake --build build --config Release
build\Release\apktest.exe "Ms. Pac-Man.apk"
build\Release\starttest.exe "Ms. Pac-Man.apk"
build\Release\modtest.exe "Ms. Pac-Man.apk" examples\mods
```

`starttest` and `modtest` are programs of their own because the game has to start where nothing ran before it.

## Running

```
build\Release\mspacman.exe "Ms. Pac-Man.apk"
```

Without the `.apk`, as with a double click on the program, it is looked for next to the program, in the current folder and in the Downloads folder, under the name `Ms. Pac-Man.apk`. When it is not there the program asks for it, and remembers the answer (in the registry, under `HKEY_CURRENT_USER\Software\MsPacMan`). A width and a height after it set the window's size; without them the window is 600x1024, or as tall as the screen has room for. The game is made for screens held upright, but the window can be resized to any shape.

- The mouse is a finger. The arrow keys and Enter move through menus, and Escape or Backspace is the device's back button.
- The texts are in the Windows language when the game has it (French, Italian, German, Japanese, Spanish, Brazilian Portuguese), and in English otherwise.
- A minimized game is suspended, as one in the background was.
- The frame rate is not limited.

A folder `mods` next to the program changes the game; see [Mods](#mods).

So far the game shows its logo page, loads everything, and goes from its title page to the main menu, with a click or Enter. Play Game, Options and Help open their pages. My Profile leads to the best score of each difficulty and to the 27 achievements. Start Game begins the chosen stage: Ms. Pac-Man moves with the arrow keys or by swiping with the mouse, stops at the walls, goes through the tunnels and eats the pellets. When all are eaten the maze blinks and the next stage begins. The four monsters leave their nest one after another, chase her, turn blue after a big pellet and can then be caught for points; when one catches her, a life is lost. After the last one, "game over" is shown and a page asks whether to go on, which can be done three times in a game. Then the results are shown, from where a new game can be started. The score, the best score of the difficulty, the lives, the fruits and the stage are shown, and the game's sounds are heard. Back (Esc), the pause button and minimizing the window pause the game: from the pause page it can be gone on with, after two seconds with a blinking "ready", or left, after a question. After stage 256 the game is won, and a page says so before the results. Back (Esc) ends the game from the title page, and asks first on the main menu. The first time, a page over the title page asks to agree to the terms. A game that is left by closing the program is gone on with the next time. When the title page or the main menu is left alone, the game shows who is who, and then plays by itself. The "Hope" maze pack, which the original sold, is not there. The log, as Android's logcat had it, goes to the standard output and the debugger. Modules that are not rewritten yet are logged there as `could not load`.

## Start-up

- The logo page shows for 4 seconds: the logo fades in from 0.5 to 1.25 seconds and out from 2.75 to 3.5. A click or Enter ends it.
- The title page has the logo as large as fits in its border, above the copyright and a "tap screen to start" that shows for a second and hides for a second. In a window wider than high, the texts are to the right of the logo.
- The main menu's buttons are below the logo, with a cherry in the space they leave; in a window wider than high they are to the right of both. When they do not fit, their list scrolls, by dragging it or with the arrow keys. The current button is lit, and is still the current one when the page comes back.
- Play Game leads to a page on how to play the first time, and from then on to the start page, with the difficulty and the stage to start at. The arrows beside the stage, or the left and right arrow keys, go through the stages reached so far and round from the last to the first; in a new game that is only the first. Both are kept for the next start.
- The game's page has the maze at the top and the place for the controls below it; in a window wider than high the controls are at both sides. The maze is as large as the largest of its 20 sizes that fits.
- On the options page a click, Enter, or the left and right arrows move an option on to its next value. The third button is the sensitivity of swipes, or with the joystick its position. In a narrow window the values go below their names. The settings are kept for the next start.
- The maze's picture is drawn into a texture once. When the graphics driver cannot do that, it is drawn in every frame instead. The functions for it are looked up by their desktop names first, because some drivers also answer to the mobile ones with functions that do nothing.
- In the maze an arrow key or a swipe is kept until the next one: she turns that way as soon as there is a road. A press of the mouse can turn her once, as soon as it has moved far enough. Two swipes from the same place within 0.3 seconds are taken for a double tap, and the second is lost, as in the original.
- With the joystick chosen, a press on one of its four sides turns her that way, and so do the arrow keys. It is in the middle below the maze, or at a side; in a window wider than high it is at the left or the right. With swipes chosen, arrows show there for the first 19 seconds how to move.
- Going on after the last life gives new lives, with the same stage, score and pellets. The score goes into the list of high scores when the results are shown.
- The results show the best score of the difficulty and, when it is a different one, the score of the game. "Retry" starts again at the stage where the game ended. Achievements reached in the game are listed in place of the picture.
- The game going on is saved with the settings, at the start of each life and stage, when the window is minimized and when the program is closed. After the next start, a click on the title page leads to the pause page with that game behind it (or to the question about going on, or the congratulations, if it was left there). A game left during a scene goes on with the stage after it. The saved game is laid out as in the original's file. As there, a game left while Ms. Pac-Man is dying goes on with her pictures from their beginning, and one left in the hidden maze is shown in the usual first maze.
- The terms are asked about until "play now" is chosen. Their link opens in the browser, and back (Esc) ends the program. In the original back does nothing there.
- The title page left alone for 15 seconds, or the main menu for 25, leads to the page about who is who and then to a game of up to 15 seconds in which Ms. Pac-Man flees from Pinky by herself, or follows it while Blinky is blue. Nothing is heard, and nothing in it counts. Any key or click leads back. A click in the first moments of the page about who is who changes the first stage's maze for a hidden one in the next game.
- An achievement that is reached is told in a box at the top, on the pause page after 3.5 seconds or on any page that is not the game's. They are kept in `mspacmana01.sav`, and those not reached yet are shown without their names. The list scrolls by dragging it, or with the keys as the help page does.
- The sounds are played through the default device of Windows. Without one the game goes on in silence.
- The help page scrolls by dragging its text. With keys, Enter takes hold of the text, the up and down arrows then scroll it, and Enter lets go; otherwise they move between the text and the button.
- A question comes up as a small box over the page, which waits until it is answered. The left and right arrows move between its buttons, and back answers "no".
- Everything in the resource pool is loaded by a second thread, which rests for 80 ms after each file while the logo is up.
- A pooled resource has a file for each of several screen sizes. The last one that fits is picked, by the window's shorter side and then its longer one; a file for the current language comes before those for every language. In a window that is nearly square, the maze's files are picked as for a narrower one.
- Fonts are sized for the window's shorter side. Two of the pool's fonts are the same file, so both have the size of whichever is loaded first.
- `generic/resourcesPoolConfiguration.rpxml` names a sprite the `.apk` does not have, `pattern_default_t21.mmg`; the game logs it and goes on.

## Status

- Done: `NamcoWorksApi::Types::String`, `StringUTF8`, `Array`, `HashMap`, all of `NamcoWorksApi::Streams` (`ApkManager`, `Stream`, `FileStream`, `ZipFileStream`, `DiskFileStream`, `MemStream`, `RMSStream`), the `zip_*` functions, `CrypterClass::DecryptByteArray`, and the Windows versions of every call into Java. The reflection class library, with the registration of every class; `nwObject` and the base, string and category properties; the kernel (`Root` and its daemons, modules, processes and signals), the event dispatcher, the thread manager, the profiler, the timer and `Split`. The file system (`Paths`, `FileDescriptor`, `FileSystem`, `CRedirector`), the resource manager and everything it uses, the int and resource properties, and the raw and text importers. The enum and bool properties, `Color`, and the image importer. `Utils`, `Rand`, `Vector2`, and the float, hexadecimal, check, colour, list, object, int array, string array and string list properties. `Vector3`, `Vector4`, `Quaternion`, `Matrix`, the vector properties, and the rest of `Color`. `Transform`, `Ray`, `Plane`, `Cubic` and `Vector2x`. `nwRectT`, `DeviceProfile`, `VertexFormat`, `RenderContext` and the `Renderer` base. The OpenGL ES 1.1 backend (`DefaultRendererOpenGL11`, `RenderContextOGLES11Android`) and the GL function loading. `Unicode`, `Font`, `TrueTypeFace` and `FontTtf`, with their importers. `MomongaSprite` and its importer, on TinyXML 2.5.3. `SortedArray`, `TextManager` and `TextRenderer`. The Grin base classes (`Container`, `GrinItem`, `Component`, `nwUID`, `WidgetEvent`), `EventHandlers`, `Bits` and `nw_property_stringUTF8`. `Widget`, `ElasticScroller`, `DynamicLayout`, `GradientFill`, the `Layer` base, `TouchOutputEvent`, and the desktop's focus, capture, modal and context menu calls. `LayeredWidget` and the colour, image, nine-grid, Momonga and text layers. `Appearance`. The rest of `Desktop` (input, gestures, keys, full screen widgets, system areas, painting and drawing widgets into textures), the input events, the `Features` interfaces and `Standard::Timer`. `Standard::Window`, `Button`, `Static`, `Frame`, `SizeWidget` and `KeyBinding`. `Standard::RichTextWidget`, `HyperLink`, `BrowserLaunch` and `BrowserManager`. `Application::Page`, `DummyPage` and `Game`, `LoadingPage`, `nwRegistry` and `RegistryUIHelper`. `ResourcesPool` and `PacManTEAPP`. `appInit`, the frame loop, the window and its OpenGL context, with mouse and keyboard input. `LogoPage`, `InitialLoadingPage`, `TitlePage`, `MenuMainPage`, `MenuTutorialPage`, `MenuStartPage`, `MenuOptionsPage`, `MenuHelpPage`, `MenuQuitAppConfirmPage`, `MenuPausePage`, `MenuQuitGameConfirmPage`, `MenuMyProfilePage`, `MenuMyProfileHighscorePage`, `MenuContinueGamePage` without the shop, `MenuGameWonPage`, `MenuResultPage` without sharing, `MenuMyProfileAchievementsPage`, `AttractPresentationPage` and `EULAPopupPage`, with the parts of `PacManTEWindow` and `CustomMenuPage` that they use (the backgrounds of the title, the menus, a table, a page of text, the pages after a game and a pop-up, the zones, the text widgets, the plain buttons with their list, and the words replaced in texts). `CustomMenuScrollableContainer`, `CustomMenuTextAppearance`, `CustomScrollableText`, `GradientLayer`, and the plain buttons of `CustomMenuButton` and those with options or a number. `SaveGame`, without the conversion of older files. `Maze`, `MazeWidget`, `CStageData`, `CProgressData`, `CBridge`, `CCoffeebreakLoop`, `CPuckmanAI`, `CGhostAI`, `CFruitAI`, `CGameLayoutCommon`, `SoundLoader`, `LeaderboardSpecific` for the three difficulties, `Achievements` and `AchievementsWidget`, and the parts of `CMaze`, `CGameLoop` and `GamePage` for a game from its start to its end. A JSON reader.
- Not planned: the maze pack with its pages and buttons.
- Next: `TunableVariables`; then the standard widgets the game does not use (`EditBox`, `SelectableList`, `TabControl`, `Table`, and the desktop's search widget and message box). The Runny animations (with `LayeredWidget::AddRunnyLayer`) and the bitmap fonts drawn from sprites (`FontGR`, `FontEx`), which the game never uses, come after. `ShaderGL11` and the other shaders are used only by the 3D world code and will come with it. The splines (`NCSpline`, `NCSpline3`) and `Perlin` are used only by the 3D world code and will come with it.

## License

The project's own code is under the MIT License, in `LICENSE`. That does not cover the libraries above, which have their own licenses, or the game: its name, characters, pictures, sounds and design belong to Bandai Namco Entertainment, and nothing here gives any right to them.
