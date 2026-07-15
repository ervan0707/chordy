# Chordy

A MIDI chord-generator plugin with a grid UI. Trigger diatonic chords by **mouse**
or a **MIDI controller** (with remappable pads/keys via MIDI-learn), hear them
through a built-in synth, and record them as a MIDI pattern in your DAW.

Builds as **AU** (GarageBand / Logic Pro), **VST3**, and a **Standalone** app from
one codebase, using **JUCE 8** and **C++17**.

## Status (v1)

- [x] Framework-agnostic chord engine (diatonic + chromatic), unit-tested
- [x] Grid UI: 7 scale degrees (I–vii) × {triad, 7th}, key/scale/octave/inversion
- [x] Built-in sounds so it's audible in any host: a natural **Piano** (bundled
      SoundFont, the default) plus oscillator presets
- [x] Host MIDI input + MIDI-learn remap (note/CC → chord slot), saved with the project
- [x] Generated chords emitted to the plugin's MIDI output (for recording in Logic)
- [x] Selectable **MIDI output device** (send chords to an IAC bus to record in GarageBand)
- [ ] Chromatic/quality view, presets, AUv3, signing/notarization — *v2/v3*

## Build

Requires Xcode, CMake ≥ 3.22, and the JUCE source in `libs/JUCE` (JUCE 8).

```sh
git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git libs/JUCE
scripts/fetch-soundfont.sh        # download the bundled piano SoundFont (not in git)
cmake -B build -DCMAKE_BUILD_TYPE=Release .
cmake --build build -j8
ctest --test-dir build            # run the core unit tests
```

The **Piano** sound is rendered from a small CC0 SoundFont ([FreePats "Upright Piano
KW"](https://freepats.zenvoid.org/Piano/acoustic-grand-piano.html)) via
[TinySoundFont](https://github.com/schellingb/TinySoundFont). The `.sf2` isn't
committed — `scripts/fetch-soundfont.sh` fetches it (the release build runs this
automatically) and it's embedded into the binary. See `assets/SOUNDFONT-LICENSE.txt`.

Artifacts land in `build/Chordy_artefacts/Release/` (AU `.component`, VST3, and the
Standalone app). `COPY_PLUGIN_AFTER_BUILD` also installs the AU/VST3 into your user
plug-in folders. Validate the AU with:

```sh
auval -v aumu Chdy Sknv
```

## Recording chord patterns

The chord expansion happens inside the plugin, so **how the chords land in your
project depends on the host**:

- **Logic Pro:** Chordy emits its chords on its MIDI output. Record-enable the track
  (or route Chordy's MIDI to a recording track) and the individual chord notes are
  captured as an editable region.
- **GarageBand:** GarageBand has **no MIDI FX slot** and does not record a plugin's
  MIDI output, so route via the **IAC bus**. The most reliable setup uses the
  **Standalone app** so Chordy doesn't compete with GarageBand for track input:
  1. Enable the *IAC Driver* in *Audio MIDI Setup* (Window → Show MIDI Studio →
     double-click IAC Driver → "Device is online").
  2. Open **Chordy.app**: set **MIDI Out** to the IAC bus, **Sound → Off (MIDI Only)**,
     and (for a controller) enable it under the gear → Audio/MIDI Settings.
  3. In GarageBand, add a Software Instrument track with the instrument you want
     (e.g. Grand Piano / Strings from the Sound Library), select it, and turn on
     input monitoring. Play chords in Chordy → GarageBand's instrument plays them.
     Hit Record to capture the notes as an editable region.

  You can also load Chordy as a plugin on its own track (works for mouse triggering);
  set **Sound → Off (MIDI Only)** to hear only the receiving instrument.

## Using your DAW's own instruments (piano / strings)

Chordy can't load GarageBand's proprietary sound library directly, but with the
routing above your chords are **played by GarageBand's / Logic's own instruments**
(Grand Piano, Strings, etc.). Set Chordy's **Sound** to *Off (MIDI Only)* so only the
DAW instrument sounds. Chordy's built-in Sound presets are just for standalone preview.

## MIDI-learn (remapping)

1. Click **MIDI Learn**.
2. Click a chord cell (it turns orange — "armed").
3. Press a pad/key or move a knob on your controller.

That control is now mapped to the chord (a small green badge shows on the cell, e.g.
`N36` for note 36 or `CC20`). Mappings are saved into the DAW project and presets.
Click **MIDI Learn** again to exit.

## Releases (automated)

Releases are fully automated with [semantic-release](https://semantic-release.gitbook.io/),
run via the [`cycjimmy/semantic-release-action`](https://github.com/cycjimmy/semantic-release-action)
GitHub Action (`.github/workflows/release.yml`) — the action installs semantic-release
and the extra plugins, so there's no `package.json` to maintain. On every push to
`main` the workflow:

1. reads your commit messages since the last release,
2. decides the next version (see below),
3. builds the AU / VST3 / Standalone and zips them,
4. creates a **GitHub Release** with generated notes and the zip attached, and
5. commits an updated `CHANGELOG.md` back to `main`.

The version bump comes from [Conventional Commits](https://www.conventionalcommits.org/):

| Commit prefix | Example | Release |
|---|---|---|
| `fix:` | `fix: correct vii° chord notes` | patch (0.0.**x**) |
| `feat:` | `feat: add chromatic grid view` | minor (0.**x**.0) |
| `feat!:` / `BREAKING CHANGE:` in body | `feat!: change preset ids` | major (**x**.0.0) |
| `chore:`, `docs:`, `refactor:`, `test:` | `docs: update readme` | no release |

## Layout

```
source/core/    framework-agnostic chord theory (no JUCE) — unit-tested
source/plugin/  AudioProcessor, editor, built-in synth, thread-safe plumbing
source/ui/      grid + cell + control-bar components
tests/          dependency-free core test runner
```
