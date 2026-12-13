# Changelog

This file summarises the changes in this tree since Motif 2.3.8, the last
upstream release (December 2017).  The git history has the details.

## Unreleased

## 2.5.1 (2026-12-13)

### Compatibility

- The libraries are SONAME 6 (`libXm.so.6`, `libMrm.so.6`,
  `libUil.so.6`, version nodes `XM_2.6`, `MRM_2.6`, `UIL_2.6`) rather
  than 5: the Motif 1.2 and pre-2.0 backward-compatibility layer is
  removed.  libXm no longer exports the 117 symbols that the
  `Obso1_2.c`, `Obso2_0.c`, `ObsoStr.c` and `ObsoXme.c` sources
  carried — the old-format `_XmString*` functions, the
  `_XmProcessTraversal`, `XmRegisterConverters`, `_XmGetColors` and
  `_XmWarning` shims of their modern equivalents, the pre-2.0 class-ext
  record aliases and the `_XmS*` resource-name strings were among them
  — and no longer has the `NO_XM_1_2_BC` fix-ups in Label, LabelG and
  List that patched up the string directions of pre-2.0 manager
  subclasses.  Programs that call any of those names move to the modern
  equivalents (`XmStringDraw` and friends, `XmProcessTraversal`,
  `XmeWarning`, ...), which they could all along.  The text cursor
  functions and `XmTextGetBaseLine`/`XmTextFieldGetBaseLine` keep their
  names, now implemented in Text.c and TextF.c, and the latter two are
  declared in `<Xm/obsolete.h>`.
- The static `Wsm` library is gone.  Only the workspace message wire
  format that mwm's remote commands use survived
  (`src/lib/Wsm/pack.c`, `utm_send.c` and the headers, trimmed to what
  mwm calls); it is compiled into mwm directly.  The `_WSMPackRequest`,
  `_WSMUnpackReply`, `_WSMGetDispInfo` and the rest of the OSF WSM
  client API were only for the removed CDE workspace management and are
  not exported from anywhere.
- The `xmbind.alias` lookup is gone.  libXm, mwm and xmbind no longer
  read `~/xmbind.alias` or `$XMBINDDIR/xmbind.alias` to pick a bindings
  file from the X server vendor string; they read `~/.motifbind` and
  otherwise use the built-in bindings, which still include the vendor
  tables libXm has always carried.  The vendor files that went with the
  alias (dec, doubleclick, hal, hp, ibm, sgi, sony, sun, sun_at) and
  `xmbind.alias` are no longer installed, and the installed `XmosP.h`
  no longer defines `XMBINDDIR`, `XMBINDDIR_FALLBACK` or `XMBINDFILE`.
  The `CDE` and `pc` files are still installed in `share/X11/bindings`
  as sample `.motifbind` files.  No current X server reported a vendor
  string the alias file matched.

### Build

- The warning list no longer turns any warning off: the `-Wno-*`
  flags for unused variables and functions, misleading indentation,
  char subscripts, unknown pragmas, division by zero,
  `-Wstringop-overread`, Clang's tautological comparisons and the
  flex fall-throughs in wml are gone, and so are the ones that hid
  missing or stale profiles under `WITH_PGO=USE`.  The libraries,
  programs, tools, tests and examples build without warnings with GCC
  and Clang, also with LTO, the sanitizers and PGO.  The dead code this
  exposed was removed, including `src/lib/Wsm/debug.c`, and mwm's
  what(1) version string now takes the project version.
- `WITH_PGO` instruments and optimizes only the code the training runs:
  libXm, libMrm, the UIL compiler and mwm.  The examples, tests and
  build tools had no profile, and with Clang their many `main()`
  functions shared one profile record.

### Code

- `XmTextField` and `XmText` crashed when their render table had no
  loaded font, as with a rendition that names a font but leaves
  `XmNfontType` at `XmAS_IS`.  They fell back to the default text render
  table, which inside a BulletinBoard is its `XmNtextRenderTable` and so
  often the same fontless table, and kept a NULL font.  They now fall
  back further to the system default render table (`XmDEFAULT_FONT`),
  still warning that the table has no font.  `XmText` no longer leaks
  the font context on that path, and setting its render table to NULL
  no longer stores the parent's table without a copy and frees it later.
- `XmeTraitGet` no longer takes the process lock.  It checks a sequence
  count that `XmeTraitSet` changes around its updates, and repeats the
  lookup under the lock only when it raced with one.  With threads
  initialised a lookup costs what it costs without them (7 ns against
  37 in `xmbench -t trait-get`), and lookups from several threads no
  longer contend (two threads: 8 ns against 240).
- Xdnd (drag and drop with GTK, Qt and the other toolkits) works both
  ways.  As the target, libXm turned every drag into one that allows
  all three operations, so that a copy became a move on a drop site
  that allows moves; it now takes the operation from the action of the
  last `XdndPosition` (`XdndActionAsk` and `XdndActionPrivate` count as
  a copy) and follows a change of it.  A drop no longer has an
  uninitialised drop action, which made drop sites reject drops at
  random.  `XdndStatus` and `XdndFinished` name the target window, go
  to the source even after the application has made a drag of its own,
  and report the action the drop site chose; `XdndFinished` reports the
  outcome of the transfer (it said that every drop had failed), and is
  no longer sent after `XdndLeave` nor followed by a stray message.
  The data is asked for at the time of `XdndDrop`, as Qt requires.
  `XdndAware` was written from a one-byte variable read as a long.  An
  Xdnd drop no longer leaves the drop site manager with the drop site
  and the destroyed drag context, which crashed when the drop site was
  destroyed and confused the next drag.  As the source, libXm offers
  version 5 to targets that know it, keeps asking for its own operation
  after a target refused it, no longer cancels a drop that takes longer
  than the selection timeout, and reads the outcome and the action of
  `XdndFinished`.  The `Xdnd` test suite drags between a raw Xlib peer
  and Motif both ways.
- `XmeRenderTableGetDefaultFont`, `XmFontListGetNextFont` and
  `_XmGetFirstFont` work for font set font lists (a `fontList` value
  ending in `:`) in UTF-8 locales.  Xlib's generic XOM loads the fonts
  of a font set only when it draws or measures text with them, and they
  failed while it had not, since the first font's ID was 0: mwm exited
  with a font set `fontList`, and Label, PushButton, ToggleButton,
  CascadeButton, List and Scale lost the font or the metrics they take
  from the default font.  libXm now loads that font by its name, once,
  and frees it with the rendition.  The `FontSet` test suite runs in
  the C locale and in UTF-8 ones.
- `XmStringDraw` and `XmStringDrawImage` with a clip rectangle give the
  GC its clip back after drawing Xft text.  For an Xft rendition they
  clipped both the XftDraw and the GC, but reset only the XftDraw, so
  whatever was drawn next with that GC stayed clipped to the text: dtwm's
  icon images, drawn with the GC of the icon labels, disappeared with
  scalable fonts.
- A font list or render table given when a widget is created is no
  longer replaced by the resource database.  `XmNfontList` and
  `XmNrenderTable` (and the `button`, `label` and `text` pairs of
  BulletinBoard, MenuShell and VendorShell) are two names of one
  field, and Xt fetches the resources the arglist does not name from
  the database after those it names: a widget created with
  `XmNfontList` got a `*renderTable` from the database, and one created
  with `XmNrenderTable` a `*FontList` (an XmComboBox's text field and
  list, for one).  The arglist value of either name now wins, in widget
  resources, gadget caches, XmText's output resources and shell
  extensions.  With only database values, `renderTable` still wins.
- `XmComboBox` keeps its render table for its text field and list.
  It passed it to them only as `XmNrenderTable`, and `XmNfontList` is
  the same field, so a font list from the resource database for text
  fields or lists (CDE writes `*XmTextField*FontList`) replaced it: the
  combo box drew its text and list in another font than its own.  It
  now passes both.
- A loosely bound `*Font` resource, which CDE's session resources and
  dtstyle set for core font programs, no longer breaks render tables
  converted from resource strings.  The `font` resource of every
  rendition matched it: an `XmFONT_IS_XFT` rendition loaded that core
  font instead of opening its Xft font, and every `renderTable` got an
  extra default rendition (`_MOTIF_DEFAULT_LOCALE`) with it, so all text
  was drawn in that one font.  An Xft rendition now takes no `font` from
  the resource database (one given in an arglist still counts).  A
  default rendition, and the decision that the first word of the string
  is a tag rather than the font of a font list, now need an entry that
  names the render table resource or the tag, by name or class
  (`*renderTable.fontName`, `*RenderTable.underlineType`,
  `*renderTable*tabList`, `*renderTable.?.fontName`), as
  `XmRenderTable(3)` describes, also when a loose entry wins the lookup;
  an entry that is found whatever that name is, like `*Font` or
  `*rc*fontName`, only gives its value to the renditions that
  exist.  Core font and font set renditions still take their font from
  `*Font`.  The `RenderTable` test suite checks both cases and that the
  converted table cache keeps the tables apart.
- The code that no configuration of this build compiled is gone: about
  21,000 lines in 327 files.  In mwm (16,400 lines) the HP-VUE and CDE
  workspace management code (`WSM`, `PANELIST`, `MWM_WSM`), the QATS test
  protocol, the `MCCABE`, `NO_WMQUERY`, `NO_HP_KEY_REMAP`, `IBM_*` and
  `OLD_COLORMAP` variants and the never-enabled debug toggles; in libXm
  the Windows and Amiga code of the bundled XPM (`FOR_MSW`, `AMIGA`) and
  its alternate layouts and debug toggles; in every library and program
  the revision-id strings (`REV_INFO`, `lint`) and the `#ifdef
  HAVE_CONFIG_H` include of a `config.h` that the CMake build never
  defined.  `include/config.h.in`, the template of the removed autoconf
  build, is gone with it.  A branch was removed only when no translation
  unit, source file or build file can define the macros it tests, so the
  portability code for other platforms and compilers and the options of
  the build (`USE_XFT`, `XM_MSGCAT`, `XM_PRINTING`, ...) stay; the
  preprocessor's output of every translation unit was compared with the
  baseline.
- The internal functions that nothing called any more are gone:
  `_XmEntryCharCountGet`, `_XmEntryRendBeginSet`, `_XmEntryRendEndSet`,
  `_XmEntryTagSet`, `GetFont`, `_XmRenditionCopy`, `_XmXftDrawDestroy`,
  `_XmSetThicknessDefault0` and the four `_XmTabBoxGet*` accessors.
  They were static, not part of the API, and the compiler had already
  inlined their callers away.
- Every `WITH_*` option combination builds without warnings now.  With
  `WITH_PRINTING`, `PrintS.c` compiled with five (an unannotated
  fall-through, an unused variable, unchecked `write` and `read` where
  a short read left the print status uninitialized, and three signedness
  comparisons); with `WITH_UIL_DEBUG`, `dump_token` kept two variables
  whose uses the dead-code removal had stripped; and with
  `WITH_FUZZERS`, the shared libraries failed to link, because the
  sanitizer-coverage calls of the instrumentation had no runtime — the
  coverage runtime is now linked into every target, the fuzz targets
  carry the full libFuzzer runtime, and the known-crash replay tests
  are registered for ASan builds alone, whose sanitizers detect the
  memory errors the reproducers carry.  A TSan run of the test suite
  found one race — in the test harness itself (an unsynchronized
  XSendEvent marker counter), which is atomic now.

### Documentation

- `doc/guide` rewritten as a technical architecture guide of sixteen
  chapters, with every excerpt taken from the sources in this tree and
  linked to them: the Xt object model, base class extensions and
  traits, resources and string tables, drawing, the widget system with
  case studies of DataField, Form and Container, a SpinBox walk-through,
  the graphics pipeline and its caches, compound strings, locking and
  memory safety, the Text and List data structures, and drag and drop.
  A new chapter on the history of Motif development, from the 1980s
  vendor toolkits and OSF to the LGPL release and the current trees,
  consolidates publicly available sources with their evidence graded.

### Security

- XPM: scanning an `XImage` whose `bitmap_unit` is zero, not a multiple
  of 8 or wider than a pixel, or whose depth is above 32, divided by
  zero or overflowed a stack variable; such images are now rejected.
- XmString layout: a string with layout direction pushes that are not
  popped (or popped on a later line) could make `XmStringExtent` and
  `XmStringDraw` loop forever or read past the string's segments, so a
  pasted or dropped compound string could hang a client.  Pops without
  a push no longer leave segments unmeasured.

### Packaging and CI

- Debian (`tools/packaging/debian`: libxm5, libmrm5, libuil5,
  libmotif-common, libmotif-dev, mwm, uil) and RPM
  (`tools/packaging/rpm/motif.spec`: motif, motif-devel) packaging.  CI
  builds it with `dpkg-buildpackage` on Debian trixie and `rpmbuild` on
  Fedora, runs the test suite, lintian and rpmlint, installs the
  packages and builds a client against them.
- The ABI job also compares with upstream Motif 2.3.8, with the
  documented differences suppressed, and compares the types of the
  installed headers and the offsets of the `_XmStrings` tables.

### Performance

- When the MIT-SHM extension is available (checked at build time, and
  per server at runtime), `_XmPutScaledImage` renders scaled and
  converted images into a shared-memory segment and puts it with
  `XShmPutImage`, which spares a copy of the whole rectangle; per-pixel
  color lookups go through the color cache instead of the colormap.
- A small program's startup makes 43 round trips to the server instead
  of 80: the virtual key bindings no longer fetch the keyboard mapping
  of every binding (34 round trips), and reads of the drag window's
  properties no longer end with an `XSync`.
- XmText finds the line of a position by bisecting its line table:
  appending to a long text was quadratic in its number of lines (10 MB
  in 1 KB lines: 3.2 times fewer instructions).
- mwm builds its client list (`_NET_CLIENT_LIST`) in an array it keeps
  and doubles, instead of reallocating it once per client every time a
  client comes or goes.
- [doc/profiling.md](doc/profiling.md): how to profile Motif with perf,
  callgrind, heaptrack and xtrace (`tools/dev/profile`), the hotspots of
  the startup, of `xmbench`, of XmText, XmList and mwm, and the startup
  cost compared with 2.3.8 and 2.4.1.  `libxmbench_preload` counts
  round trips in libxcb, so that they are also counted where libX11 is
  linked with `-Bsymbolic-functions`, and prints its counts at exit with
  `XMBENCH_REPORT=1`.
- The input method is opened when a widget first gets the keyboard focus
  or asks for its input context or the XIM, not when the first text
  widget registers with `XmImRegister`.  `XOpenIM` reads the compose
  table of the locale, which dominated a small program's start: for
  hello_motif (one shell, a RowColumn, a Label, a PushButton and a Text)
  the peak heap went 1.28 MB → 400 KB, the allocations 14,673 → 4,227
  and the instructions 55.9 M → 16.6 M (heaptrack and callgrind against
  the tree before), because a text widget that never gets the focus, as
  most in a form, never needs the input method.  The values a text
  widget gives the input method when it is created (font, colors,
  preedit callbacks, spot and area) are kept until then and given to
  the input context when it is created.
- `XmStringParseText` reads ASCII bytes one at a time in C and UTF-8
  locales instead of running `mblen` on each: creating a compound string
  from text takes 45 % less time (`xmbench -t xmstring-create`, 1033 to
  570 ns/op).
- XmText remembers the state it last set on its GCs (foreground,
  background, tile, function, clip rectangle and stipple origin) and
  changes only what differs.  Moving the cursor sends 7 requests to the
  server instead of 19 and needs 36 % less time (`text-cursor`).
- XmScrollBar repaints its slider only when its rectangle changes.  A
  list grows or shrinks its scrollbar's slider by a fraction of a pixel
  on every item added, which redrew the slider each time: adding 100,000
  items sends 1,400 requests instead of 500,000 and takes 75 % less time
  (`list-add`).

## 2.5.0 (2026-10-04)

Changes since 2.4.1.  The release is 2.5.0 rather than 2.4.2 because
the libraries no longer export the internal symbols that 2.4.1 did
(see below), although they keep SONAME 5.

### Compatibility

- The libraries keep SONAME 5 (`libXm.so.5`, `libMrm.so.5`, and now
  `libUil.so.5`, which used to be static only), with file version 5.0.0.
  abidiff against an upstream 2.3.8 build shows that the ABI is not
  compatible: `XmPrimitivePart` and `XmGadgetPart` lost the
  `OM22_COMPATIBILITY` member `tool_tip_string`, so every widget record
  and subclass part offset moved; the `_XmStrings` tables were re-ordered,
  so 1624 of the 1692 `XmC*`/`XmR*`/`XmS*` macros compiled into 2.3.8
  programs name other strings; and `_XmEditResCheckMessages`,
  `XmDataFielddf_ClearSelection` and `XmDataFielddf_SetCursorPosition` are
  no longer exported.  Programs and widgets built against 2.3.8 must be
  rebuilt.
- The shared libraries export only their API, through version scripts
  with the version nodes `XM_2.5`, `MRM_2.5` and `UIL_2.5`: libXm went
  from 3224 to 1742 exported symbols, libMrm from 336 to 218 and libUil
  from 433 to 50.  The symbols that are gone are internal (`_Xm*` that
  the old export lists already marked internal, the vendored nanosvg,
  the Idb/Urm internals, the UIL parser's `yyparse` and `yylex`).  The
  internal headers (`*I.h`, `Mrm/IDB.h`, `Mrm/Mrm.h`, ...) are no longer
  installed.  See [doc/abi-policy.md](doc/abi-policy.md).
- `XmStringCreate`, `XmStringCreateLocalized`, `XmStringLtoRCreate`,
  `XmStringCreateSimple` and `XmStringCreateLtoR` take `const char *`.
- Every installed header can be included on its own and from C++
  (C linkage for `<Xm/obsolete.h>` and `<uil/UilSymGl.h>`, no `register`
  in prototypes, a fixed `extern "C"` block in `PanedP.h`).
- New function `MrmOpenHierarchyFromBufferWithSize`, which takes the size
  of the UID buffer so that it can be validated.
- `<Xm/DataF.h>` now declares the seventeen exported `XmDataField`
  functions it lacked, and `<Xm/TabList.h>` declares
  `XmTabAttributesFree` (it declared the misspelt `XmTabAttibutesFree`,
  which is kept as a macro).
- `XmDataField` is now a subclass of `XmTextField`, as its manual page
  always said, instead of a copy of it.  `XmIsTextField()` is true for a
  DataField, so the `XmTextField*` functions, `XmTextGetString` and the
  other `XmText*` functions that accept a TextField, SpinBox,
  BulletinBoard's `XmNtextTranslations` and RowColumn's text alignment
  all handle it.  It gets TextField's selection, clipboard and drag and
  drop code, translations and resource defaults.  The `XmDataField*`
  functions and the exported `_XmDataField*` ones remain, as wrappers.
- `XmTextField` has the `XmNalignment` resource that only DataField had:
  `XmALIGNMENT_END` keeps the end of the text at the right margin.  The
  new `alignment` member of `XmTextFieldPart` is in what was tail
  padding, so the size of the record and the offsets of the other
  members did not change (abidiff: compatible change).  The `alignment`
  member of `XmDataFieldPart` is unused; `XmDataField_alignment()` reads
  the TextField one.

### Security

A review of the code that parses data from other X clients and from
files fixed a large number of memory-safety bugs.  See
[SECURITY.md](SECURITY.md) for the classes of issues.  In summary:

- Drag and drop: the Motif drag protocol messages, drop site and
  receiver-info properties, the shared atoms and targets tables and
  XDND data are bounds-checked and byte-swapped correctly; a remote drop
  site stream can no longer cause a use-after-free.
- Clipboard and selections: clipboard records, format registrations and
  item counts read from the root window are validated; selection
  replies (`TARGETS`, `INSERT_SELECTION`, compound text) are checked
  for type and length; waits for a foreign clipboard owner are bounded.
- XmString and render tables: byte streams are validated before use,
  tag counters and segment counts can no longer overflow, render table
  properties from other clients are parsed safely, and render table
  reference counting is fixed.
- Strings and buffers: fixed-size `strcpy`/`sprintf`/`strcat` buffers
  across Xm (virtual key bindings, font names, path names, warning
  texts, colour names, input method modifiers) were replaced or bounded.
- Images: the bundled XPM code is fixed for CVE-2022-44617,
  CVE-2022-46285, CVE-2023-43788, CVE-2023-43789 and a buffer writer
  overflow, and never runs external decompressors (CVE-2022-4883); the PNG, JPEG
  and SVG loaders check sizes and overflow, and the image cache has no
  use-after-free or lock imbalance left.
- Mrm: UID files are validated (record and data entry reads, B-tree
  indexes, compression tables, widget records, argument lists,
  literals, icons, compound strings) and cyclic widget trees are
  rejected.
- UIL compiler: buffer overflows in the lexer, the listing, file names,
  the `.wmd` database reader and literal handling were fixed; a
  robustness test feeds it pathological input.
- mwm: client-supplied menus (`_MOTIF_WM_MENU`), window manager
  properties, `WM_NORMAL_HINTS`, session client data and `@file`
  bitmap labels are no longer trusted; the shell-based `cpp` config
  file path is gone.
- Translations: five translated messages had printf conversions that
  did not match their arguments; the build now rejects such
  translations.
- Earlier, fixes for issues reported by Coverity in the UIL compiler,
  Mrm, DataField, Text, TabStack and the geometry code.

### Build

- CMake is the only build system (3.16 or later).  It honours
  `CMAKE_BUILD_TYPE`, builds as C17 with GNU extensions, never writes
  into the source tree, refuses in-source builds and supports
  cross-compiling (`MOTIF_HOST_TOOLS`).  The `GNUmakefile` is a small
  wrapper around it.
- Hardening flags are on by default (`WITH_HARDENING`); new options
  `WITH_UBSAN`, `WITH_TSAN`, `WITH_MSAN`, `WITH_LTO`, `WITH_CPU_NATIVE`
  and `WITH_NINJA_POOL_JOBS`; the sanitizer and coverage options work.
- The install provides `motif.pc`, `mrm.pc` and `uil.pc` and a CMake
  package (`find_package(Motif CONFIG)` with `Motif::Xm`, `Motif::Mrm`
  and `Motif::Uil`), installs only what users need, and installs
  `system.mwmrc` where mwm looks for it.
- Optimized builds use `-fno-semantic-interposition` and, with
  immediate binding, `-fno-plt`; `WITH_PGO=GENERATE|USE` builds with
  profile-guided optimization.
- `WITH_MESSAGE_CATALOG=ON` generates the C message catalogs from the
  symbolic sources and builds, checks and installs the German, Spanish,
  French, Italian and Japanese translations.  These are now UTF-8 and
  contain every message id.

### Code

- HP-UX and AIX code removed; `demos` renamed to `src/examples`.
- The `workspace` demo and its `WsmDemo` library are gone: the demo needs
  the workspace manager protocol of Mwm 2.0, which this mwm does not
  implement, so it could never connect.
- Performance: `XmForm` sorts and sizes its children in O(n log n) and
  `XmContainer` appends children without walking their level; `XmList`
  scrolls by copying the rows that stay visible and no longer rescans
  every item on selection or deletion; the Xft fonts, colours and draws
  are cached per display; traits, gadget caches and extension records
  use cheaper lookups; menus, ScrollBar autorepeat, `XmGetVisibility`
  and the input method spot location make fewer X requests; the
  Text gap buffer grows geometrically.  `xmbench` (`--target bench`)
  measures these.
- `DataF.c` shrank from 8683 lines, plus 748 in the removed `DataFSel.c`,
  to about 570 now that DataField subclasses TextField.  Fixed on the
  way: DataField installed a pointer to a local variable as its transfer
  trait; setting `XmNpicture` registered the picture check a second time,
  so a rejected character called `XmNpictureErrorCallback` twice; and
  the picture check leaked a copy of the value for every character it
  checked.  `XmTextFieldReplaceWcs` still freed a string literal when its
  argument did not convert to the locale's encoding; that had been fixed
  only in DataField's copy.
- UIL compiler: on 64-bit big-endian machines (s390x, ppc64) every
  binary expression on integers or booleans, such as `2 + 3` or
  `6 ^ 3`, compiled to 0.  The operands were read as an `int` overlaying
  the high half of a `long`.

### Tests and CI

- Legacy test trees that no longer built were removed; the old
  interactive XmString programs remain, unbuilt, in `src/tests/XmString`.
- The libcheck suite builds with `WITH_TESTS=ON` and runs under CTest,
  with the X11 suites under xvfb-run.  It covers XmString, every widget
  class, Text and TextField, i18n conversions and Form/List/Container
  layout; every `.uil` file in the tree is compiled and loaded with Mrm;
  Text and mwm are driven with real input through xdotool (mwm in a
  nested Xephyr); a visual test compares a rendered scene with a golden
  image; `abi.exports.*` check the version scripts against the headers.
- libFuzzer targets for the parsers of untrusted input
  (`WITH_FUZZERS=ON`, Clang) and a `coverage` target with a ratchet.
- CI covers glibc and musl Linux, 32-bit x86, big-endian s390x and
  FreeBSD with GCC and Clang, ASan/UBSan builds, packaging on Debian and
  Fedora, static analysis with ratcheted baselines, ABI comparison and
  reproducible builds.

### Documentation

- New manual pages for the `XmLog`, `XmeXpm`, TabBox, TabStack,
  `XmTabbedStackList`, DataField, DropDown, `XmI18List` and creation
  functions that had none.
- `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `AUTHORS` and the
  API and ABI policy (`doc/abi-policy.md`); the README describes the
  build as it is.

## 2.4.1 (2025-09-03)

- A logging facility, the `XmLog` functions in `<Xm/Log.h>`, always
  built in, with `LOG_LEVEL` and `LOG_OUTPUT` build options.
- K&R function definitions converted to prototypes throughout; legacy
  SVR4/SYSV, VMS, HP-UX and AIX code removed; `NeedFunctionPrototypes`
  conditionals removed.
- Builds with current GCC and Clang and on Alpine Linux (musl); many
  compiler warnings fixed.
- Documentation of the toolkit architecture in `doc/guide`.

## 2.4.0 (2025-08-23)

The first release of this tree, continuing from the upstream
repository after 2.3.8.

- Fixes for upstream bugs 1624 to 1708 that were committed upstream
  after 2.3.8 but never released.
- The bundled XPM code was updated to libXpm 3.5.12 (upstream, 2023).
- Fixes from other maintained Motif trees, including MrmOpenHierarchyPerDisplay
  crashing (bug 1161), `XmList` ringing the bell with
  `XmQUICK_NAVIGATE` (bug 1210) and `XmTextSetInsertionPosition` in
  modify/verify callbacks (bug 1366).
- Motif 2.2 compatibility (`OM22_COMPATIBILITY`) and imake support
  removed; the autotools build modernised; GCC 15 build errors fixed;
  unsafe `sprintf`, `tempnam` and `fprintf` uses replaced.
- The libtool library version became 5:0:0 (`libXm.so.5`).
- LGPL-2.1 licence text added; a clang-format style; GitHub and
  GitVerse CI.
