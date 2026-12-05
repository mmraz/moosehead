# Moosehead MUD: A Multi-User Dungeon Game Engine with Modern Infrastructure

Moosehead is a feature-rich MUD (Multi-User Dungeon) game engine that combines classic DikuMUD gameplay with modern infrastructure and development practices. It provides a robust foundation for text-based multiplayer gaming with support for character classes, spells, combat, clans, and extensive customization options.

The project builds upon the DikuMUD/Merc codebase while adding significant enhancements including Docker containerization, automated testing, continuous integration, and a RESTful HTTP API. Key features include:

- Complete MUD game engine with support for combat, magic, skills, and character progression
- Clan system with halls, skills, and alliances
- Extensive spell system with over 200 spells and effects
- Live editing (OLC) capabilities for game content
- Modern HTTP API for external integrations
- Docker-based development and deployment workflow
- A small collection of unit tests
- CI workflow and Kubernetes deployment scripts
- A local Docker volume backup script
- Comprehensive [item list](https://docs.google.com/spreadsheets/d/1ZtGP1EvX6mS6D_E57067qJYIVuVS6fQpzZF7GdRK9vA/edit?gid=918610314#gid=918610314) with filtering and sorting

## How to Play

A production version of the game is available at `ruinsofmidgaard.com:4000`.  To play via telnet:

```
telnet ruinsofmidgaard.com 4000
```

## Development and deployment

Run the tests with `./bin/test.sh`. To build and run the game locally with Docker,
use `./bin/dev-reload.sh`; add `--olc` for the online creation build or `--tail`
to follow the container logs. Local game data is stored in the `mud-data` Docker
volume. `./bin/backup-docker-volume.sh ENV_FILE` backs up that local volume;
it does not back up the Kubernetes volume.

C source and headers use the version of `clang-format` in `.clang-format-version`.
Run `./bin/check-format.sh` to check them; set `CLANG_FORMAT` to the executable
path if needed. Hand-formatted data files are listed in `.clang-format-ignore`;
individual tables can use `// clang-format off` and `// clang-format on`.
To hide the formatting-only commit in local blame output, run
`git config blame.ignoreRevsFile .git-blame-ignore-revs`. The ignore file names
that commit directly; if the formatting branch is squashed or rebased when
merged, update the file to the resulting commit SHA.

Use `./bin/build-image.sh IMAGE[:TAG]` to build an image. For Kubernetes setup,
data seeding, and deployment, see [deploy/README.md](deploy/README.md).

## Player-facing changes

For changes players should know about, include a `## [player]` section in the
pull request description with a concise, player-friendly explanation. Omit the
section for internal changes; an empty or repeated section fails PR validation.
The section extends until the next level-one or level-two heading.

Release-based player notes are still under development. For now, deployed
change notes continue to use the versioned entries described in the
[deployment documentation](deploy/README.md#deployment-change-notes).

## HTTP API

A read-only HTTP API is available:

- `GET /` -- retrieve a list of endpoints
- `GET /build` -- get the current game build version
- `GET /players` -- list of online players
- `GET /races` -- list of playable races
- `GET /classes` -- list of playable classes
- `GET /help?query=<topic>` -- search help for <topic>

## Unordered Todos

* Update gods
* Remove non-unix-architecture code -- partially done
* GitHub pages
* DevOps
  * Restore from backup (dev & prod)
* Add command to get build version information
* Issues
  * VNUM data errors on startup
  * Replace local function declarations at the top of files with including the header where possible
  * `str_cmp` re-implemented in db.c
  * `skill_lookup` move from `magic.c` -> `skills.c`
  * `slot_lookup` move from `magic.c` -> `db.c`
  * `clear_string` move out of `live_edit.c`
  * Many source files need a lot of includes... is there a better organization strategy?
  * `recycle.h` clean up