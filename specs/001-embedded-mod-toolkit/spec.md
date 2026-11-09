# Feature Specification: Embedded Mod Toolkit

**Feature Branch**: `001-embedded-mod-toolkit`

**Created**: 2026-11-09

**Status**: Draft

**Input**: User description: "Embedded modding toolkit for the game builds. The game build for every platform (Android
armv7, Android arm64, the Linux port, and future ports) embeds a toolkit that loads mods; one mod binary must run
unchanged on every game build, and the matching builds must stay byte-identical. Mods are WebAssembly modules run by
an embedded WAMR runtime [...] Android game builds (a non-matching libGTASA.so repackaged into the APK) don't exist yet
and are part of the scope." (full text in the `/speckit-specify` invocation; prototype findings summarised under
Assumptions). Refined: "pc port is included. mods will need file access to load files/data from. network is also
interesting for multiplayer mods and other things"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A player runs a mod on any platform (Priority: P1)

A player has their own copy of the game and a mod file someone else published. They put the file in their game's mods
folder and start the game. The mod runs, whether the player is on an armv7 Android phone, an arm64 Android phone,
the Linux port or the PC port. The player never needs a version of the mod made for their platform.

**Why this priority**: this is the toolkit's reason to exist (constitution, Principle I). Without it, nothing else in
this spec has value.

**Independent Test**: take one example mod, install it unchanged on each supported game build, start a game and
check that the mod's visible effect (its log output and, for a mod that changes something, the change) is the same on
all of them.

**Acceptance Scenarios**:

1. **Given** a game build for any supported platform and a mod file in its mods folder, **When** the game starts,
   **Then** the mod is loaded and its startup code runs, and the game's log says so by the mod's name.
2. **Given** a mod that acts every frame, **When** the player is in a game on any supported platform, **Then** the
   mod's per-frame code runs once for each game frame, with the same results on every platform for the same game
   state.
3. **Given** the same mod, **When** it is copied byte for byte between platforms, **Then** it runs on each
   without being rebuilt, converted or renamed.
4. **Given** a mod that ships its own data files (models, text, settings), **When** it loads them, **Then** it finds
   them by the same paths and reads the same bytes on every platform.

---

### User Story 2 - A broken mod never takes the game down (Priority: P1)

A player installs a mod that turns out to be broken: the file is corrupt, it asks for game functions this game
version doesn't offer, it crashes, or it reads memory it doesn't own. The game keeps running, tells the player which
mod failed and why, and the other mods keep working.

**Why this priority**: mods come from anyone. If one bad mod can crash or corrupt the game, players stop installing
mods at all. It ranks with Story 1 because a toolkit without it isn't safe to ship.

**Independent Test**: a set of deliberately broken test mods (corrupt file, missing function, crash at startup, crash
after a few frames, out-of-bounds access, a mod that never returns) installed together with one working mod, on each
platform: the game runs, each broken mod is reported and disabled, and the working mod keeps running.

**Acceptance Scenarios**:

1. **Given** a mod file that isn't a valid mod, **When** the game starts, **Then** it is skipped with a message naming
   the file and the reason, and the game starts normally.
2. **Given** a mod that needs a game function this game version lacks, **When** the game starts, **Then** the mod is
   refused at load time, before any of its code runs, with a message naming the missing function.
3. **Given** a mod that fails while running (a crash, an out-of-bounds access), **When** it fails, **Then** that mod
   alone is disabled for the rest of the session, the failure is logged, and the game and other mods continue.
4. **Given** a mod whose code doesn't return within its time budget, **When** the budget runs out, **Then** the mod
   is stopped and disabled, and the game continues.

---

### User Story 3 - A modder writes and tests a mod once (Priority: P2)

A modder downloads the toolkit's development kit, writes a mod against its documented game interface, builds one mod
file and tests it on whichever platform they own. They publish that file, confident it works on the others.

**Why this priority**: players only get mods if modders can make them easily. It depends on Stories 1 and 2 existing.

**Independent Test**: a person who hasn't seen the toolkit follows the development kit's guide from nothing to a
working mod that logs the player's health, on one platform, and the resulting file then runs unchanged on the other
platforms.

**Acceptance Scenarios**:

1. **Given** the development kit and its guide, **When** a modder follows them, **Then** they produce a mod file that
   loads on every supported game build.
2. **Given** a mod built against an older version of the game interface, **When** it is run on a game build with a
   newer interface, **Then** it works unchanged.
3. **Given** a mod that needs a newer interface than the game build offers, **When** it is loaded, **Then** it is
   refused with a message saying which interface version it needs and which the game has.

---

### User Story 4 - A mod keeps its own files and settings (Priority: P2)

A mod loads the data it ships with, reads the game's own data files, and saves its settings or progress between
sessions. It can't touch the player's other files, other mods' files or the game installation.

**Why this priority**: most real mods need data beyond their code (the maintainer: "mods will need file access to
load files/data from").

**Independent Test**: a test mod that reads a file from its own package, reads one of the game's data files, writes
a settings file, and is restarted and reads the settings back; and tries to open a path outside its area and is
refused. Run unchanged on every platform.

**Acceptance Scenarios**:

1. **Given** a mod package with data files, **When** the mod opens one by its path inside the package, **Then** it
   reads the file's contents, on every platform.
2. **Given** a mod, **When** it writes a file to its own data area and the game is restarted, **Then** the file is
   still there for that mod and no other.
3. **Given** a mod, **When** it opens a path outside its package, its data area or the game's data (an absolute path,
   `..`, another mod's area), **Then** the request is refused and the mod is told why.
4. **Given** paths that differ only in letter case or separator, **When** a mod uses them, **Then** they resolve the
   same way on every platform, whatever the platform's file system does.

---

### User Story 5 - A player installs the modding-enabled game on Android (Priority: P2)

A player with their own legally obtained copy of the game on Android turns it into the modding-enabled game build,
using a tool the project provides, and installs it on their device. No game files come from the project.

**Why this priority**: Android is two of the three platforms, and no game build for it exists yet; until one does,
Story 1 can only be shown on Linux.

**Independent Test**: on a machine with the player's own APK and OBBs, run the provided tool for armv7 and for arm64,
install each result on a matching device or emulator, start the game and see the example mod's log output.

**Acceptance Scenarios**:

1. **Given** the player's own APK, **When** they run the project's tool, **Then** they get an installable,
   modding-enabled game for their device's architecture, built from the project's source.
2. **Given** that installed game, **When** the player adds a mod to its mods folder and starts it, **Then** the mod
   runs as in Story 1.
3. **Given** the project's repository and releases, **When** anyone inspects them, **Then** they contain no game
   files, original or modified.

---

### User Story 6 - A mod talks over the network (Priority: P3)

A multiplayer mod connects players' games to each other or to a server; other mods fetch content or report
statistics. The player decides whether a mod may use the network.

**Why this priority**: the maintainer wants it ("network is also interesting for multiplayer mods and other
things"), but it adds a security surface and depends on Stories 1, 2 and 4.

**Independent Test**: two game builds on different platforms, each with the same test mod, exchange messages through
the toolkit after the player allowed it; with permission refused, the same mod's network calls fail cleanly and the
game runs on.

**Acceptance Scenarios**:

1. **Given** a mod that declares it uses the network, **When** it is first loaded, **Then** the player is asked
   (or the game's settings say) whether to allow it, and the answer is remembered per mod.
2. **Given** permission, **When** the mod connects to another game or a server, **Then** messages arrive intact and
   in order, between any two supported platforms.
3. **Given** no permission, **When** the mod tries to use the network, **Then** the call fails with a clear reason
   and the mod keeps running.
4. **Given** a network that drops or stalls, **When** a mod is waiting on it, **Then** the game never stalls: network
   calls never block the game's frame.

---

### User Story 7 - Maintainers check every change on every platform (Priority: P3)

A contributor changes the toolkit, the game interface or the game source. The project's checks show, before the
change merges, that the matching builds are still identical and that the same test mods still behave the same on
every game build.

**Why this priority**: it keeps Stories 1–3 true over time (constitution, Principle V), but the first release can
start with these checks run by hand.

**Independent Test**: open a change that breaks one platform's mod behaviour on purpose; the checks fail and name the
platform.

**Acceptance Scenarios**:

1. **Given** any change, **When** the checks run, **Then** both matching builds are compared with the originals and a
   difference fails the change.
2. **Given** a change to the toolkit or interface, **When** the checks run, **Then** each platform's game build is
   built and the same set of test mod files is run in it, unattended, past the title menu and into a game, and the
   results are compared across platforms.

---

### Edge Cases

- A mod that never returns from a callback (an endless loop): stopped by its time budget (Story 2), never freezes the
  game.
- A mod that holds a handle to a game object (a ped, a vehicle) after the game has removed it: every use of the stale
  handle is refused safely, and the mod is told the object is gone. The check is the game's own (the slot's
  reference, 7 bits), so a handle kept while its slot is reused 128 times could name the new object, as with the
  game's scripts; the guide tells modders to drop handles once an object is gone.
- Two mods with the same name, or the same file twice: both reported, only the first loaded.
- An empty or missing mods folder: the game starts normally and says no mods were found.
- A mod built with language features the toolkit doesn't allow: refused at load time with a message saying which
  feature.
- A mod that floods the log: its output is rate-limited so it can't fill storage or slow the game.
- The game's frame rate with many mods loaded: per-mod time is measured and a mod over its budget is reported (and
  disabled at the hard limit).
- A mod on a platform where an optional game feature doesn't exist (e.g. touch controls on Linux or PC): the
  interface offers only what every platform has (constitution, Principle I), so this can't arise for interface
  functions.
- Two mods replacing the same game behaviour at the same hook point: detected at load, only one gets it, and the
  player is told (FR-034).
- A mod replacing behaviour that a third mod only observes: both work; observers run in load order around whichever
  version of the behaviour runs.
- A mod that fills its data area: writes beyond its storage quota are refused, and the player is told.
- A mod that opens many files or connections and never closes them: per-mod limits; everything is closed when the mod
  is disabled or the game exits.
- A mod path with characters some file systems reject (`:` on Windows, a trailing dot): refused on every platform, so
  a mod can't work on one platform and fail on another.
- Network messages between a 32-bit and a 64-bit game build: the same bytes on the wire, whatever the platforms.
- A player offline, or a platform's firewall prompt: network calls fail cleanly (Story 6) and the mod is told why.

## Requirements *(mandatory)*

### Functional Requirements

**Compatibility and builds**

- **FR-001**: Every supported platform's game build MUST include the toolkit: Android armv7, Android arm64, the
  Linux port and the PC port, and every later port.
- **FR-002**: One mod file MUST load and behave the same on every supported game build, without being rebuilt or
  converted for any platform.
- **FR-003**: Mods MUST NOT depend on where anything sits in the game's binary, or on its data layouts or pointer
  sizes. Rebuilding the game, or a change to the game's source that keeps the interface, MUST NOT break any mod.
- **FR-004**: The matching builds MUST stay byte-identical to the originals; the toolkit MUST NOT change them, and
  MUST reach the game builds without changing the shared game source.
- **FR-005**: A game build without mods installed MUST behave exactly as the same build without the toolkit.

**Loading and isolation**

- **FR-006**: The game MUST load every mod file found in the mods folder at startup, before the game's first frame,
  and report each by name, loaded or refused with a reason.
- **FR-007**: A mod MUST only be able to affect the game, files and network through the toolkit's interface. It MUST
  NOT be able to reach the game's memory, the file system, the network or devices any other way.
- **FR-008**: A mod that is invalid, needs interface functions or versions the game lacks, or uses disallowed
  language features MUST be refused at load time before any of its code runs.
- **FR-009**: A mod that fails while running, or exceeds its time budget (counted in the mod's own instructions, so
  the verdict is the same on every platform and machine), MUST be disabled for the rest of the
  session without affecting the game or other mods, and the failure MUST be logged with the mod's name and reason.
- **FR-010**: A mod's log output MUST be attributed to it and rate-limited.

**Game interface**

- **FR-011**: The game interface MUST be versioned. A released interface function MUST NOT change or disappear; new
  versions only add functions. A mod states the interface version it needs.
- **FR-012**: The interface MUST refer to game objects (peds, vehicles, objects and the like) by the same kind of
  handle the game's own scripts use, checked on every use; a stale or invalid handle MUST be refused, never
  dereferenced. A handle MUST give access to what its game class already has (its members, by the original's names),
  each access checked; members whose values can't cross the interface the same way on every platform aren't
  offered.
- **FR-013**: Values crossing the interface MUST have the same size and meaning on every platform.
- **FR-014**: The interface MUST let mods run code at startup and once per game frame, and react to game events.
  Each event MUST be its own callback with its own fixed arguments, never one generic callback with untyped values.
  The first release MUST offer at least the new-game event.
- **FR-037**: Mods MUST be able to draw text on screen from a render callback the toolkit calls once every frame,
  wherever the game is (title menu, menus, in a game), at the end of the frame's drawing, so their text is on top of
  the game, the HUD and menus. Drawing outside that callback MUST be refused. Positions and sizes MUST be independent
  of the screen's resolution, so a mod's text lands in the same place on every platform. The toolkit's own messages
  to the player (FR-030's notice) MUST be drawn the same way, after the mods'.
- **FR-015**: The first release's interface MUST let mods observe game state, change it (set values, spawn and
  remove objects, each change validated) and replace the game's behaviour at the hook points the toolkit lists as
  replaceable.
- **FR-034**: When more than one loaded mod replaces the same behaviour at the same hook point, the toolkit MUST
  detect it at load time, before any of their code runs, and MUST NOT let more than one of them replace it. It
  MUST tell the player which mods conflict and on which hook point, and which mod got the hook point.
- **FR-035**: Which mod wins a conflict MUST follow a rule that is the same on every platform and every run.
  By default it is the first mod in load order, and the player MUST be able to change that choice. The other
  mods MUST NOT be left half-working: each MUST either load without that replacement or be refused as a whole. A
  mod declares, for each replacement, which of the two it wants.
- **FR-036**: Observing a hook point (running code before or after the game's own) MUST NOT count as a conflict:
  any number of mods can observe the same hook point, in load order.
- **FR-016**: Interface names for game things MUST follow the original game's names as the debug information gives
  them (constitution, Principle IV).

**Files**

- **FR-025**: A mod MUST be able to read the files in its own package, read the game's data files, and read and write
  files in its own persistent data area.
- **FR-026**: Every other path MUST be refused: absolute paths, paths leaving those areas, other mods' areas, the
  player's files.
- **FR-027**: Mod paths MUST use one form on every platform (forward slashes, one rule for letter case, a common set
  of allowed characters), and MUST resolve to the same file on every platform.
- **FR-028**: Each mod's data area MUST have a storage quota and per-mod limits on open files.

**Network**

- **FR-029**: A mod MUST declare that it uses the network, and MUST NOT use it until the player has allowed it for
  that mod. The player MUST be able to withdraw the permission.
- **FR-030**: Once the player has allowed it, a mod MUST be able to connect to any host and port and to accept
  connections (host a game or a server), over the connection types every supported platform offers. When asking,
  the player MUST be told that a permitted mod can send and receive anything, anywhere.
- **FR-031**: Network calls MUST NOT block the game's frame, and MUST behave the same and put the same bytes on the
  wire on every platform.
- **FR-032**: Per-mod limits MUST cap open connections, and everything MUST be closed when the mod is disabled or
  the game exits.

**Hook points**

- **FR-017**: Each point where the game calls into mods (startup, per frame, each event) MUST be listed in the
  toolkit's documentation, and MUST work on every supported game build.
- **FR-018**: Mod callbacks MUST run at the same point of the game's frame on every platform.

**Android game builds**

- **FR-019**: The project MUST provide a tool that builds the modding-enabled Android game, for armv7 and arm64, from
  the player's own copy of the game and the project's source.
- **FR-033**: The PC port MUST include the toolkit from its first playable build, with the same interface version
  as the other game builds at that time.
- **FR-020**: Neither the repository nor any release MUST contain game files, original or modified.

**Development kit**

- **FR-021**: The project MUST provide a development kit: the interface's declarations, a build setup that produces
  one mod file for all platforms, example mods and a guide.
- **FR-022**: The development kit MUST state which mod language features are allowed, and the game MUST refuse mods
  that use others (FR-008).

**Verification**

- **FR-023**: The project MUST provide a set of test mods, working and deliberately broken, and a way to run them in
  each platform's game build unattended, including getting from the title menu into a game without a player.
- **FR-024**: A change to the toolkit or interface MUST pass the test mods on every supported game build, with the
  same file of each mod on every platform (constitution, Principle V). The project's CI can't run Android, so Android
  game builds are tested locally, in an emulator where one is available and on real devices before a release; a
  change whose Android run didn't happen says so.

### Key Entities

- **Mod**: what a modder publishes and a player installs: one code binary for every platform, plus any data files
  it ships, as one package. It has a name, the interface version it needs, the interface functions it uses, the
  callbacks it provides and the permissions it asks for (network).
- **Mod data area**: a mod's own persistent, private storage, kept between sessions, with a quota.
- **Permission**: a player's per-mod decision to allow something beyond the default (network use).
- **Game build**: a platform's playable game with the toolkit built in; offers one interface version.
- **Matching build**: the byte-identical reference build for armv7 or arm64; never includes the toolkit.
- **Game interface**: the versioned, add-only set of functions a mod can call, and of callbacks the game calls.
- **Handle**: a mod's reference to a game object, the game's own script reference; becomes invalid when the object is
  removed.
- **Hook point**: a place in the game build where the game calls into the toolkit (startup, each frame, an event).
  Observable by any number of mods. Some are also replaceable, by at most one mod at a time. Game objects among its
  arguments reach mods as handles, never as pointers.
- **Event**: something the game tells mods about (a new game), each with its own callback.
- **Conflict**: two or more loaded mods replacing the same hook point; resolved at load time, the same way on every
  platform.
- **Mods folder**: where a player puts mod files; one per game installation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The same example and test mods, byte for byte, produce the same results on every supported game build:
  100% of the test mods.
- **SC-002**: 0 game crashes or freezes caused by any mod in the broken-mod test set, on every platform; every broken
  mod is reported with its name and reason.
- **SC-003**: Both matching builds stay identical to the originals on 100% of changes that merge.
- **SC-004**: With the example mods installed, the game's frame time grows by less than 2% over the same build without
  mods, on each platform's reference device.
- **SC-005**: A modder new to the toolkit gets from the development kit to a running mod in under 30 minutes by
  following the guide.
- **SC-006**: A mod built against interface version N runs unchanged on every later game build: 100% of the archived
  test mods from earlier interface versions.
- **SC-007**: A player turns their own copy of the game into the modding-enabled Android game and sees a mod run in
  under 15 minutes, following the guide.
- **SC-008**: 100% of the file-escape attempts in the test set (absolute paths, `..`, other mods' areas, rejected
  characters) are refused, on every platform.
- **SC-009**: Two game builds on different platforms running the same multiplayer test mod exchange 10,000 messages
  with none lost, reordered or corrupted, and no frame takes longer because of the network.
- **SC-010**: 100% of the conflicting-mod pairs in the test set are detected at load time and reported to the player,
  with the same result on every platform; 0 conflicts are first seen while the game is running.

## Assumptions

Decided with the maintainer, and recorded in the constitution (v1.5.0):

- Mods are WebAssembly modules, run by the WAMR runtime embedded in each game build. Its interpreter runs on every
  platform first. A compiled tier (WAMR's fast JIT, x86-64 only; or its ahead-of-time compiler, which covers i386,
  ARMv7, AArch64 and x86-64 but needs LLVM) is a later feature, and MUST NOT change what a mod does.
- Hooks reach the game builds without editing `src/`: link-time wrapping where the call crosses objects, configure-time
  patches (as `port/linux/patches/` does) elsewhere.
- Handles are the game's own script pool references (e.g. what `CPools::GetPedRef` returns).

From the Linux-port prototype (WAMR 2.4.5, i386, one machine; worktree `agent-a2750ed9297799737`):

- Wrapping the per-frame update and a startup function works, and a mod loaded inside the real game.
- WAMR's fast interpreter ran float maths about 9.6× slower than native (the classic interpreter about 26×), and each
  call between game and mod cost about 25–40 ns: enough for per-frame logic, not for per-entity work at scale.
- Link-time wrapping misses calls inside the same source file (the title menu's update): some hook points will need
  patches.
- Headless runs stay on the title menu, so FR-023's unattended runs need a test-only way into a game.
- On 32-bit hosts WAMR checks mod memory accesses in software, which costs more than on 64-bit hosts.
- clang's default WebAssembly features need WAMR's bulk-memory and reference-types support; FR-022 pins the allowed
  set.
- The Linux port didn't build on `main` because one of its patches stopped applying; fixing that is a prerequisite,
  outside this feature.

Decided with the maintainer after the plan's analysis:

- Android game builds are tested in an emulator, locally: CI can't run it, so it isn't a merge requirement. Real
  devices before a release.
- Pointers among a hook's arguments reach mods as handles; that is enough for the first release. Handles give access
  to their game class's members.
- Each event is its own callback; the new-game event is the first test of them.
- Mods draw text from their render callback, called every frame at the end of the frame's drawing, wherever the game
  is; it shows on top of everything.
- Work on this feature doesn't need GitHub issues.

Defaults chosen for this spec:

- The mods folder is in the game's own user-files directory on each platform; a player-facing mod menu is out of
  scope for the first release.
- File access: read-only for the mod's own package and the game's data files, read-write only in its own data area
  (Story 4). Writing to game files or other mods' areas isn't allowed.
- Network use needs a per-mod permission from the player (Story 6); devices (camera, location, microphone) stay out
  of reach.
- Mods don't write to save games in the first release.
- Each mod callback has a time budget (soft limit reported, hard limit disables the mod); the exact limits are set
  during planning from measurements.
- The PC port is in scope (maintainer decision). It isn't started yet (`docs/roadmap.md`), so its game build is a
  dependency: its acceptance tests run once it plays. Principle I of the constitution names it (v1.3.0 on).
- Network access is in scope for mods; a ready-made multiplayer mode for the game, and keeping players' game states
  in sync, are for mods to build on top, not part of this feature. iOS is out of scope.
- Mod signing, a mod store and automatic updates are out of scope.
