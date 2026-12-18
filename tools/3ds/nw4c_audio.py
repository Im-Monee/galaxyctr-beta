#!/usr/bin/env python3
"""Convert Super Mario Galaxy's audio into the 3DS sound formats (NW4C) with pysar-core.

Usage:
    python nw4c_audio.py <AudioRes folder> <output folder>

<AudioRes folder> is the game's own files/AudioRes (SMR.szs, Stream/*.ast, ...), unmodified.
The output folder gets Galaxy.bcsar and stream/*.bcstm, the files the port's NW4C audio reads
from smg/files/NW4C (platform/3ds/host/bcsar.c, nw4c_io.c, stream.c).

Needs the pysar-core package (pip install pysar-core), the library behind Ogu99's Pysar 2.
"""

import argparse
import dataclasses
import hashlib
import math
import shutil
import sys
import time
from pathlib import Path

import pysar_core
from pysar_core.formats import FileKind
from pysar_core.formats.nw import war
from pysar_core.formats.nw.common import ItemType, make_item_id
from pysar_core.formats.support import Target
from pysar_core.kind_changes import making
from pysar_core.kind_changes.new_sounds import Encoding
from pysar_core.model import wave_archive_lists, wave_contents
from pysar_core.model.cleanup import remove_unused
from pysar_core.model.families import language_of_archive
from pysar_core.model.items import SequenceSound
from pysar_core.model.jaudio_game import profiles
from pysar_core.model.new_files import new_wave_archive
from pysar_core.model.players import fitting_player
from pysar_core.model.sources.sequences import code_of
from pysar_core.model.wave_archive_numbers import wave_archives_named_by
from pysar_core.pasting import paste_sound, porting
from pysar_core.pasting.merged_banks import for_sdk, merged_bank
from pysar_core.pasting import scores
from pysar_core.pasting.scores import score_of
from pysar_core.pasting import seq_writing
from pysar_core.pasting import sequences as sequence_pasting
from pysar_core.pasting.seq_writing import seq_code
from pysar_core.platform import Platform
from pysar_core.playback.options import Variation, played_settings
from pysar_core.playback.sequences import banks_of, played_code, played_sequence
from pysar_core.playback.variations import sequence_variations
from pysar_core.rendering.instruments import Banks, Instruments
from pysar_core.rendering.systems import SOUND_SYSTEMS
from pysar_core.sequence.bytecode import Sequence
from pysar_core.sequence.commands import AllocTrack, ExCommand, ExOpcode, Jump, Note, Opcode, Simple, Variable
from pysar_core.sequence.dialect import DIALECTS
from pysar_core.sequence.events import TrackParameter
from pysar_core.sequence.jaiseq.bytecode import ends_flow as jai_ends_flow
from pysar_core.sequence.jaiseq.bytecode import references_of
from pysar_core.sequence.jaiseq.commands import Instruction, JumpTable
from pysar_core.sequence.jaiseq.commands import Opcode as JaiOpcode
from pysar_core.sequence.jaiseq.registers import JaiRandom, Operation
from pysar_core.sequence.languages import language_for
from pysar_core.sounds import envelope, oscillators
from pysar_core.sounds.nw import wave_archive_index, wave_ids_in
from pysar_core.sounds.programs import with_instruments
from pysar_core.workspace import Workspace

# The version this script was written and checked with. Another one may convert differently.
PYSAR_CORE_VERSION = "0.1.0b1"

# The one wave archive every bank plays from. It is created first, so it is wave archive 0,
# the one the console's NW4C audio loads (nw4c.h, Nw4cArchive.waveArchiveFile).
SHARED_WAVES = "GalaxyWaves"


# ##############################################################################################
# # Every sound of the game, pasted into a new 3DS archive                                     #
# #                                                                                            #
# # pysar-core's paste_sound() rebuilds a sound for another platform: a sequence gets a CSEQ   #
# # and a bank with the instruments it plays, a stream gets a .bcstm in DSP-ADPCM. The streams #
# # are read from the source's Stream folder next to SMR.szs.                                  #
# ##############################################################################################
def paste_all(source, target, report, limit=None, names=None, progress=None, bank_extras=None):
    """bank_extras, a list, gets (bank item, {(program, wave in the bank): Extras}) per sound
    whose instruments have what a CBNK cannot hold (see Galaxy.jaudio below)."""
    sounds = [sound for sound in source.sounds if not names or sound.name in names][:limit]
    started = time.monotonic()
    for number, sound in enumerate(sounds):
        if progress:
            progress(number, len(sounds), sound.name)
        chosen_extras.clear()
        pasted = paste_sound(source, sound, target)
        if chosen_extras and bank_extras is not None:
            made = next((each for each in reversed(target.sounds) if each.name == sound.name), None)
            if made is not None and getattr(made, "banks", None):
                bank_extras.append((made.banks[0], dict(chosen_extras)))
        for note in pasted.notes:
            report(f"{sound.name}: {note}")
        if number % 250 == 0:
            print(f"  {number} of {len(sounds)} sounds, {time.monotonic() - started:.0f} s", flush=True)


# ##############################################################################################
# # All waves in one wave archive                                                              #
# #                                                                                            #
# # Pasting gives every bank a wave archive of its own, so a wave played by many sounds is     #
# # stored once per sound (about 20000 waves, a 300 MB archive). The console's NW4C audio      #
# # expects one archive with every wave (nw4c_waves.c loads the waves a sound can play from    #
# # it). Each bank's wave IDs are pointed at that archive; a wave with the same bytes as one   #
# # already there is reused. The banks' own archives are then removed as unused.               #
# #                                                                                            #
# # The shared archive is written once with all its waves: adding them one by one             #
# # (wave_contents.add_wave) copies the archive's whole record of wave origins at every wave,  #
# # and the undo history keeps each copy, which ran out of memory on the whole game.           #
# ##############################################################################################
def merge_waves(archive, bank_extras=()):
    """bank_extras (paste_all's): their (program, wave) keys become the shared archive's waves."""
    shared = archive.wave_archives[0]
    shared_id = make_item_id(ItemType.WAVE_ARCHIVE, 0)
    waves = wave_contents.waves(archive, shared)
    stored = {hashlib.sha1(data).digest(): index for index, data in enumerate(waves)}  # sha-1 -> index
    extras_of = {id(bank): extras for bank, extras in bank_extras}

    with archive.history.edit("Merge the wave archives"):
        for bank in list(archive.banks):
            file = bank.file
            if file is None:
                continue
            named = wave_archives_named_by(file)
            contents = file.contents
            extras = extras_of.get(id(bank))
            regions = list(program_waves(contents)) if extras else []  # (program, wave ID) before the merge
            before = [wave_id.wave_index for _, wave_id in regions]
            read = {}  # wave archive index -> its waves (a bank's own archive, read once)
            for wave_id in wave_ids_in(contents):
                number = wave_archive_index(wave_id)
                if number is None or number == 0:
                    continue
                if number not in read:
                    read[number] = wave_contents.waves(archive, archive.wave_archives[number])
                data = read[number][wave_id.wave_index]
                key = hashlib.sha1(data).digest()
                if key not in stored:
                    stored[key] = len(waves)
                    waves.append(data)
                archive.history.set(wave_id, "wave_archive_id", shared_id)
                archive.history.set(wave_id, "wave_index", stored[key])
            if extras:
                merged = {}
                for (program, wave_id), local in zip(regions, before):
                    if (program, local) in extras:
                        merged[(program, wave_id.wave_index)] = extras[(program, local)]
                extras.clear()
                extras.update(merged)
            # The bank's table of wave IDs is rebuilt from its notes when it is written.
            archive.history.set(contents.layout, "wave_ids", [])
            wave_archive_lists.follow(archive, file, named)

        version = archive.target.version(FileKind.WAVE_ARCHIVE)
        archive.replace_file_data(shared, war.write(war.WaveArchive(waves, archive.platform, version)))

    remove_unused(archive)
    return len(waves)


def program_waves(contents):
    """(program, wave ID) of every velocity region of a CBNK, in order."""
    for program, instrument in enumerate(getattr(contents, "instruments", ())):
        if instrument is None:
            continue
        for key_region in instrument.key_regions.entries():
            if key_region is None:
                continue
            for region in key_region.velocity_regions.entries():
                if region is not None:
                    yield program, region.wave_id


# ##############################################################################################
# # Sounds the game steers: one transcription per case                                         #
# #                                                                                            #
# # pysar-core turns a JAudio sequence into a CSEQ by playing it once and writing down what    #
# # it heard (pasting/porting.py). That is exact for most sounds, but some choose while they   #
# # play:                                                                                      #
# #   - from a port the game writes: the combo level (port 11), Mario or Luigi (port 12, 20 is #
# #     Luigi), the ground under a footstep (ports 11 and 12), ...;                            #
# #   - at random: Mario's voices pick one of a few recordings, footsteps vary.                #
# # Played once, such a sound keeps one choice forever.                                        #
# #                                                                                            #
# # Here such a sound is played for every case: for each set of port values pysar-core knows  #
# # for Galaxy (sequence_variations, its game profile), and with CASE_SEEDS seeds of JAudio's  #
# # random generator when the sequence draws random numbers. Each distinct performance is      #
# # written as its own part of one CSEQ, all parts sharing one bank. The CSEQ starts with a    #
# # dispatcher:                                                                                #
# #   - it draws its own random number into CHOICE_VARIABLE (0 to CASE_SEEDS - 1);             #
# #   - it compares the game's ports, which the console writes into the sound's local         #
# #     variables of the same number (snd/JASTrack.cpp, JASTrack::writePort), with each case's #
# #     values, and jumps to that case's group; values no case has play the game's default    #
# #     (ports at 0, as JAudio reads a port the game never wrote);                             #
# #   - inside a group, the random number picks a part as often as its seeds did.              #
# # Port 10 is left out: the console's NW4C audio applies it as the voices' low-pass filter.   #
# ##############################################################################################
FILTER_PORT = 10
GAME_PORTS = range(16)  # the root track's ports, the ones JASTrack::writePort sets
CASE_SEEDS = 48
CHOICE_VARIABLE = 47  # track variable 15 of track 0: no transcription uses variables

# Sound name -> number of parts, for the summary.
steered = {}


def reachable(source, sound):
    """The JAudio commands the sound can reach from its start: jumps, calls, tables, child tracks."""
    code, entry = code_of(source, sound)
    positions = {id(command): index for index, command in enumerate(code.commands)}
    seen, todo, found = set(), [entry], []
    while todo:
        command = todo.pop()
        if command is None or id(command) in seen:
            continue
        seen.add(id(command))
        found.append(command)
        todo.extend(references_of(command))
        index = positions.get(id(command))
        if not isinstance(command, JumpTable) and not jai_ends_flow(command, code.dialect) and index is not None:
            if index + 1 < len(code.commands):
                todo.append(code.commands[index + 1])
    return found


def instructions(source, sound, *opcodes):
    return [c for c in reachable(source, sound) if isinstance(c, Instruction) and c.opcode in opcodes]


def uses_random(source, sound):
    """True when the sound can draw a JAudio random number (REG or REG_I with RANDOM)."""
    found = instructions(source, sound, JaiOpcode.REG, JaiOpcode.REG_I)
    return any(command.operands and command.operands[0] == Operation.RANDOM for command in found)


def read_ports(source, sound):
    """The game ports the sound reads (readport), without the filter's."""
    found = instructions(source, sound, JaiOpcode.READ_PORT)
    ports = {command.operands[0] for command in found if isinstance(command.operands[0], int)}
    return sorted(port for port in ports if port in GAME_PORTS and port != FILTER_PORT)


def port_presets(source, sound):
    presets = []
    for variation in sequence_variations(source, sound):
        ports = {port: value for port, value in variation.ports.items() if port in GAME_PORTS and port != FILTER_PORT}
        if ports and ports not in presets:
            presets.append(ports)
    return presets


def performed_score(source, sound, ports, seed):
    """The sound's performance with these port values and random seed (porting.transcribed, with both given)."""
    variation = Variation(ports=ports)
    played = played_sequence(source, sound, variation)
    settings = played_settings(source, sound, variation)
    settings["random"] = JaiRandom(seed)
    player = language_of_archive(source).player(
        played_code(source, sound, played, variation),
        played.start,
        voices=banks_of(source, sound),
        voice_limit=SOUND_SYSTEMS[source.family].voices,
        **settings,
    )
    performance = porting._performed(player)
    if performance.end is None and performance.loop is None:
        return None
    return score_of(performance, porting.language_of(source.family))


def cases_of(source, sound, dialect):
    """The sound's distinct performances, and per port group how many seeds gave each. None: one case only."""
    seeds = CASE_SEEDS if uses_random(source, sound) else 1
    groups = [{}, *port_presets(source, sound)]
    if seeds == 1 and len(groups) == 1:
        return None

    scores = {}  # (CSEQ bytes, programs) -> score
    counted = []  # (ports, {case: seeds})
    for ports in groups:
        counts = {}
        for seed in range(seeds):
            score = performed_score(source, sound, ports, seed)
            code = None if score is None else seq_code(score, dialect, "case")
            if code is None:
                return None
            data, _ = language_for(code.sequence).encode(code.sequence)
            case = (bytes(data), tuple(sorted(code.programs.items(), key=lambda item: item[1])))
            scores.setdefault(case, score)
            counts[case] = counts.get(case, 0) + 1
        if not counted or counts != counted[0][1]:  # a group that plays like the default adds nothing
            counted.append((ports, counts))
    if len(scores) == 1:
        return None
    return scores, counted


def dispatcher(groups, starts, tracks):
    """The CSEQ's first commands: the random draw, the port compares and the jumps to each part."""
    def picking(counts):
        cases = list(counts)
        if len(cases) == 1:
            return [Jump(target=starts[cases[0]])]
        commands, total = [], 0
        for case in cases[:-1]:
            total += counts[case]
            commands.append(ExCommand(opcode=ExOpcode.CMP_LT, variable=CHOICE_VARIABLE, argument=total))
            commands.append(Jump(target=starts[case], conditional=True))
        return commands + [Jump(target=starts[cases[-1]])]

    head = [AllocTrack(tracks=tracks)]
    if any(len(counts) > 1 for _, counts in groups):
        head.append(ExCommand(opcode=ExOpcode.RANDVAR, variable=CHOICE_VARIABLE, argument=CASE_SEEDS - 1))
    blocks = []
    for ports, counts in groups[1:]:
        block = picking(counts)
        blocks += block
        for number, (port, value) in enumerate(sorted(ports.items())):
            head.append(ExCommand(opcode=ExOpcode.CMP_EQ, variable=port, argument=value, conditional=number > 0))
        head.append(Jump(target=block[0], conditional=True))
    return head + picking(groups[0][1]) + blocks


def ported_in_cases(source, sound, target, label):
    """porting.ported_to_seq for a steered sound: every case in one CSEQ. None: not steered, or not possible."""
    dialect = DIALECTS[target.family]
    found = cases_of(source, sound, dialect)
    if found is None:
        return None
    scores, groups = found

    # One bank for all parts: every instrument any part plays, numbered in order of first use.
    programs = {}
    for _, instruments in scores:
        for instrument, _ in instruments:
            programs.setdefault(instrument, len(programs))
    bank = sdk_bank(merged_bank(banks_of(source, sound), list(programs)))

    commands, labels, starts, codes, tracks = [], {}, {}, {}, 0
    for number, case in enumerate(scores):
        code = seq_code(scores[case], dialect, f"{label}_{number}", programs=programs)
        if code is None:
            return None
        start = code.sequence.labels[code.label]
        # The dispatcher allocates every part's tracks, as only a sequence's first command can. A part
        # keeps its own allocation, which is skipped there (nw4c_seq.c), so it also plays from its label.
        if isinstance(start, AllocTrack):
            tracks |= start.tracks
        commands += code.sequence.commands
        labels[code.label] = starts[case] = start
        codes[case] = code
    head = dispatcher(groups, starts, tracks or 1)
    sequence = Sequence([*head, *commands], {label: head[0], **labels}, dialect)

    # Each part, played from its own label, must play its case (as ported_to_seq checks).
    played = Banks([Instruments(bank)])
    left_out = porting.seq_left_out(dialect)
    sdk = {(0, program): instrument for instrument, program in programs.items()}
    for case, code in codes.items():
        if not porting._plays(scores[case], sequence, code.label, played, code.tracks, sdk, left_out=left_out):
            return None
    # And the whole CSEQ, played from the start with a group's port values in the variables and the
    # random draw on each part's first number, must play that part's case: this checks the dispatcher.
    for ports, counts in groups:
        first = 0
        for case, count in counts.items():
            settings = {"variables": ports, "choices": {0: first}}
            code = codes[case]
            if not porting._plays(scores[case], sequence, label, played, code.tracks, sdk, settings, left_out=left_out):
                return None
            first += count
    steered[sound.name] = len(scores)
    return porting.Port(sequence, label, bank, notes=[])


# ##############################################################################################
# # Sounds a port drives while they play: values read from the variable                        #
# #                                                                                            #
# # A few looping sounds read a port again at every round: the remix note timers and the      #
# # torpedo alarm wait as long as the port says, and the game shortens it as time runs out.   #
# # No set of cases can follow that. Such a sound is played with LINEAR_VALUES in the port;   #
# # where the CSEQs differ only in some numbers, each a * port + b, the CSEQ of the first     #
# # value gets those numbers from the variable instead: SETVAR, MULVAR and ADDVAR into        #
# # WORK_VARIABLE right before the command, whose number becomes that variable (the _v        #
# # prefix). It is checked with one more value, CHECK_VALUE.                                   #
# ##############################################################################################
LINEAR_VALUES = (3, 7, 12)
CHECK_VALUE = 20
WORK_VARIABLE = 46  # track variable 14 of the track that runs the command
NUMBERS = ("argument", "length", "time")


def number_fields(command):
    return [name for name in NUMBERS if hasattr(command, name)]


def linear_in(values, numbers):
    """(a, b) with numbers[i] == a * values[i] + b for every i, in integers; None otherwise."""
    (x0, x1), (y0, y1) = values[:2], numbers[:2]
    if (y1 - y0) % (x1 - x0):
        return None
    a = (y1 - y0) // (x1 - x0)
    b = y0 - a * x0
    return (a, b) if all(a * x + b == y for x, y in zip(values, numbers)) else None


def ported_linear(source, sound, target, label):
    """porting.ported_to_seq for a sound one port drives while it plays. None: not one, or not linear."""
    ports = read_ports(source, sound)
    if len(ports) != 1 or uses_random(source, sound) or port_presets(source, sound):
        return None
    port = ports[0]
    dialect = DIALECTS[target.family]
    scores = [performed_score(source, sound, {port: value}, 0) for value in LINEAR_VALUES]
    if None in scores:
        return None
    programs = {}
    for score in scores:
        code = seq_code(score, dialect, label)
        if code is None:
            return None
        for instrument in sorted(code.programs, key=code.programs.get):
            programs.setdefault(instrument, len(programs))
    codes = [seq_code(score, dialect, label, programs=programs) for score in scores]

    # The same commands in each CSEQ, jumps to the same places; only numbers may differ.
    lists = [code.sequence.commands for code in codes]
    if len({len(commands) for commands in lists}) != 1:
        return None
    places = [{id(command): index for index, command in enumerate(commands)} for commands in lists]
    driven = []  # (command, field, a, b)
    for same in zip(*lists):
        if len({type(command) for command in same}) != 1:
            return None
        for name in ("target", "opcode", "key", "velocity", "tracks", "variable", "conditional", "track"):
            values = [getattr(command, name, None) for command in same]
            if name == "target":
                values = [None if v is None else where.get(id(v)) for v, where in zip(values, places)]
            if len(set(map(repr, values))) != 1:
                return None
        for name in number_fields(same[0]):
            numbers = [getattr(command, name) for command in same]
            if len(set(map(repr, numbers))) == 1:
                continue
            if not all(isinstance(number, int) for number in numbers):
                return None
            line = linear_in(LINEAR_VALUES, numbers)
            if line is None:
                return None
            driven.append((same[0], name, *line))
    if not driven:
        return None

    # The first CSEQ, with the driven numbers read from the port's variable.
    sequence = codes[0].sequence
    before = {}
    for command, name, a, b in driven:
        work = [ExCommand(opcode=ExOpcode.SETVAR, variable=WORK_VARIABLE, argument=Variable(port))]
        if a != 1:
            work.append(ExCommand(opcode=ExOpcode.MULVAR, variable=WORK_VARIABLE, argument=a))
        if b:
            work.append(ExCommand(opcode=ExOpcode.ADDVAR, variable=WORK_VARIABLE, argument=b))
        setattr(command, name, Variable(WORK_VARIABLE))
        before.setdefault(id(command), []).extend(work)
    commands = []
    for command in sequence.commands:
        commands += before.get(id(command), [])
        commands.append(command)
    first = {key: work[0] for key, work in before.items()}  # jumps to a driven command run its work first
    for command in commands:
        target_command = getattr(command, "target", None)
        if target_command is not None and id(target_command) in first:
            command.target = first[id(target_command)]
    labels = {name: first.get(id(command), command) for name, command in sequence.labels.items()}
    sequence = Sequence(commands, labels, dialect)

    bank = sdk_bank(merged_bank(banks_of(source, sound), list(programs)))
    played = Banks([Instruments(bank)])
    sdk = {(0, program): instrument for instrument, program in programs.items()}
    left_out = porting.seq_left_out(dialect)
    for value in (*LINEAR_VALUES, CHECK_VALUE):
        score = performed_score(source, sound, {port: value}, 0)
        settings = {"variables": {port: value}}
        if score is None or not porting._plays(
            score, sequence, label, played, codes[0].tracks, sdk, settings, left_out=left_out
        ):
            return None
    steered[sound.name] = 1
    return porting.Port(sequence, label, bank, notes=[])


# ##############################################################################################
# # Releases that fade as on the Wii                                                           #
# #                                                                                            #
# # A JAudio release is a table: from the note's level to silence along one of four curves    #
# # (JASOscillator.cpp: linear, square, square root, sample cell, read over 16 steps). Mostly  #
# # linear in level, so a note stays loud and drops at the end. A NintendoWare release falls   #
# # evenly in decibels. pysar-core picks the release that reaches silence (-90.4 dB) when the  #
# # JAudio table ends; with the other curve that release is at -45 dB halfway, when JAudio's   #
# # is at -6 dB, so the heard tail ended early (owner's console test, 7 Dec: pause menu, the   #
# # domes, the talk button, the scenario stars sounded short, without their echo).             #
# #                                                                                            #
# # Here the release is the one that follows the JAudio fall closest over what can be heard,   #
# # the first AUDIBLE tenths of a decibel: for instruments (oscillators._release) and for the  #
# # releases sequences set themselves (simple_adsr, the scores' seq_envelope).                 #
# ##############################################################################################
AUDIBLE = 600  # 60 dB, in the envelope's tenths of a decibel
STEP_MILLISECONDS = 2.0
JAUDIO_CURVES = (
    # JASOscillator::sCurveTableLinear, sCurveTableSquare, sCurveTableSqRoot, sCurveTableSampleCell
    (1.0, 0.9375, 0.875, 0.8125, 0.75, 0.6875, 0.625, 0.5625, 0.5, 0.4375, 0.375, 0.3125, 0.25, 0.1875, 0.125,
     0.0625, 0.0),
    (1.0, 0.9682459831237793, 0.9354140162467957, 0.9013879895210266, 0.8660249710083008, 0.8291559815406799,
     0.790569007396698, 0.75, 0.7071070075035095, 0.66143798828125, 0.6123719811439514, 0.55901700258255,
     0.5, 0.433012992143631, 0.3535529971122742, 0.25, 0.0),
    (1.0, 0.8789060115814209, 0.765625, 0.6601560115814209, 0.5625, 0.4726560115814209, 0.390625,
     0.3164060115814209, 0.25, 0.1914059966802597, 0.140625, 0.09765619784593582, 0.0625, 0.03515620157122612,
     0.015625, 0.00390625, 0.0),
    (1.0, 0.9704890251159668, 0.7812740206718445, 0.5462809801101685, 0.39979198575019836, 0.28931498527526855,
     0.21210399270057678, 0.15747599303722382, 0.1126129999756813, 0.08178959786891937, 0.057985201478004456,
     0.04364150017499924, 0.03082370012998581, 0.023712899535894394, 0.015259300358593464, 0.00915555004030466,
     0.0),
)


def jaudio_curve(kind, done):
    """JASOscillator::updateCurrentValue: the curve's weight of the old level, done from 0 to 1."""
    table = JAUDIO_CURVES[kind & 3]
    position = 16.0 * min(max(done, 0.0), 1.0)
    index = min(int(position), 15)
    part = position - index
    return (1 - part) * table[index] + part * table[index + 1]


def jaudio_fall(level, segments, rate):
    """(milliseconds, tenths of a dB below level) along a JAudio release, until AUDIBLE.
    segments: (curve, ticks, target level) as in the oscillator's release table."""
    points, start_ms, start = [], 0.0, level
    for kind, ticks, target in segments:
        milliseconds = oscillators.table_seconds(ticks, rate) * 1000
        steps = max(int(milliseconds / STEP_MILLISECONDS), 1)
        for step in range(1, steps + 1):
            weight = jaudio_curve(kind, step / steps)
            value = start * weight + target * (1 - weight)
            below = AUDIBLE if value <= 0 else min(-200 * math.log10(value / level), AUDIBLE)
            points.append((start_ms + milliseconds * step / steps, below))
            if below >= AUDIBLE:
                return points
        start_ms += milliseconds
        start = target
    return points


def heard_release(points):
    """The NintendoWare release value (0-127) whose even fall is closest to these points."""
    def distance(value):
        rate = envelope.fall_rate(value)
        return sum(abs(min(rate * ms, AUDIBLE) - below) for ms, below in points)
    return min(range(envelope.MAX_VALUE + 1), key=distance)


pysar_release = oscillators._release


def instrument_release(oscillator, direct_release, sustain):
    """oscillators._release, fitted to the heard fall."""
    course = oscillators.course_of(oscillator.attack)
    level = 0.0 if course.end == oscillators.MODE_STOP else course.level * oscillator.scale + oscillator.vertex
    if direct_release:
        ticks = direct_release & oscillators.DIRECT_RELEASE_TICKS
        segments = [(direct_release >> oscillators.DIRECT_RELEASE_CURVE_SHIFT, ticks, 0.0)]
    elif oscillator.release is None or oscillator.release_continues:
        return pysar_release(oscillator, direct_release, sustain)
    else:
        segments = []
        for mode, ticks, value in oscillator.release:
            if mode >= oscillators.FIRST_END_MODE:
                break
            segments.append((mode, max(ticks, 0), value / oscillators.LEVEL_ONE))
    points = jaudio_fall(level, segments, oscillator.rate) if level > 0 and segments else []
    return heard_release(points) if points else pysar_release(oscillator, direct_release, sustain)


pysar_seq_envelope = scores.seq_envelope


def sequence_envelope(attack, hold, decay, sustain, release):
    """envelopes.seq_envelope (simple_adsr), with the release fitted to the heard fall."""
    found = pysar_seq_envelope(attack, hold, decay, sustain, release)
    ticks = 0 if release is None else release & oscillators.DIRECT_RELEASE_TICKS
    if not ticks:
        return found
    points = jaudio_fall(1.0, [(release >> oscillators.DIRECT_RELEASE_CURVE_SHIFT, ticks, 0.0)], 1.0)
    return dataclasses.replace(found, release=heard_release(points)) if points else found


# ##############################################################################################
# # Glides between tied notes                                                                  #
# #                                                                                            #
# # JAudio glides a note from the last one (setlastnote, note flags 0x40 and 0x80): the talk   #
# # button's blip (SE_SM_TALK_BUTTON_APPEAR) is 71 falling from 91 in 2 ticks, tied to 86     #
# # rising from 71 in 4. The score keeps a sweep for each tied note, but pysar-core's writer   #
# # (seq_writing._TrackBuilder._note) wrote every tied note with length 1 and only the first   #
# # sweep, and a NintendoWare sweep lasts the note's length: the first glide took one tick,    #
# # the tied note got the first one's sweep, and the blip jumped instead of rising (owner's    #
# # console test, 7 Dec). Here each tied note gets its own sweep pitch (0xE3) and, as length,  #
# # its sweep's ticks: in tie mode the length does not end the note, it only times the sweep.  #
# # The console's engine sweeps tied notes too (nw4c_seq.c, setSweep).                         #
# ##############################################################################################
pysar_note = seq_writing._TrackBuilder._note


def sweep_steps(sweep):
    if sweep is None or sweep.ticks <= 0:
        return 0
    steps = round(sweep.semitones * seq_writing.SWEEP_STEPS)
    return seq_writing._clamp(steps, -seq_writing.MAX_SWEEP, seq_writing.MAX_SWEEP)


def tied_note(self, note):
    """seq_writing._TrackBuilder._note, with a sweep for every tied note."""
    if not note.ties:
        return pysar_note(self, note)
    tick = note.tick
    program = self.programs[note.instrument]
    if program != self.program:
        self.program = program
        self.add(tick, Simple(opcode=Opcode.PRG, argument=program))
    pan = seq_writing._clamp(round(note.pan * seq_writing.SEQ_PAN_RANGE), seq_writing.MIN_PAN, seq_writing.MAX_PAN)
    if pan != self.pan:
        self.pan = pan
        self.simple(tick, Opcode.INIT_PAN, seq_writing.PAN_CENTER + pan)
    if note.envelope != self.envelope:
        self._envelope(tick, note.envelope)
    self.add(tick, Simple(opcode=Opcode.TIE, argument=1))
    parts = [(tick, note.key, note.velocity, note.sweep)]
    parts += [(tie.tick, tie.key, tie.velocity, tie.sweep) for tie in note.ties]
    for when, key, velocity, sweep in parts:
        steps = sweep_steps(sweep)
        if steps != self.sweep:
            self.sweep = steps
            self.simple(when, Opcode.SWEEP_PITCH, steps)
        self.add(when, Note(key=key, velocity=seq_writing._velocity(velocity), length=sweep.ticks if steps else 1))
    if note.end is not None:
        self.add(note.end, Simple(opcode=Opcode.TIE, argument=0))


# ##############################################################################################
# # What a JAudio instrument has and a CBNK cannot hold                                       #
# #                                                                                            #
# # pysar-core's for_sdk() drops a JAudio instrument's oscillators and effects before writing  #
# # the bank (oscillators.left_out names them; pysar-core reports nothing). In Galaxy:         #
# #   random effects (JASInstRand): every note's pitch or volume times base + range x a       #
# #     random -1..1, on 300 instruments; the bases are not 1 (pitch 1.015 on 61 instruments, #
# #     volume 0.95 on 111), so the conversion was off on average too;                         #
# #   pitch oscillators: a pitch table run with the note (JASChannel::effectOsc multiplies the #
# #     pitch by it), on 8 instruments of about 24 sounds, the spin up and down of machines.   #
# # The bases go into the bank (the region's tuning and volume). The rest goes into          #
# # Galaxy.jaudio, a file of our own beside the archive, which the console's engine reads     #
# # (nw4c_seq.c, nw4cSetExtras): per bank, program and wave, the random ranges and the pitch  #
# # table as (curve, seconds, ratio) segments. The key/velocity sense effects (6 instruments) #
# # change nothing (1.0 to 1.0) and are left out.                                             #
# #                                                                                            #
# # How a bank's instruments reach the file: sdk_bank() replaces for_sdk() and keeps each     #
# # bank's extras by (program, wave in that bank); ported_to_seq() keeps those of the bank    #
# # its port uses; paste_all() gives them to the bank item the sound got; merge_waves() turns  #
# # the bank's waves into the shared archive's; write_extras() writes them with each bank's   #
# # number in the archive.                                                                     #
# ##############################################################################################
EXTRAS_FILE = "Galaxy.jaudio"
EXTRAS_MAGIC = b"GJIX"
EXTRAS_VERSION = 1
SEGMENTS = 4  # pitch table segments kept for the attack and for the release (Galaxy's have 1-2)

pysar_for_sdk = for_sdk
made_extras = {}    # id(bank written by sdk_bank) -> (that bank, {(program, wave): extras})
chosen_extras = {}  # the extras of the port ported_to_seq returned last


@dataclasses.dataclass
class Extras:
    pitch_range: float = 0.0   # relative: the pitch is times 1 + this x a random -1..1
    volume_range: float = 0.0
    attack: tuple = ()         # pitch table segments: (curve 0-3, seconds, ratio)
    release: tuple = ()

    def __bool__(self):
        return bool(self.pitch_range or self.volume_range or self.attack or self.release)


def table_segments(table, oscillator):
    """A JAudio table as (curve, seconds, value) segments, up to its end mode (loop, hold, stop)."""
    found = []
    for mode, ticks, value in table or ():
        if mode >= oscillators.FIRST_END_MODE:
            break
        seconds = oscillators.table_seconds(max(ticks, 0), oscillator.rate)
        found.append((mode & 3, seconds, value / oscillators.LEVEL_ONE * oscillator.scale + oscillator.vertex))
    return tuple(found[:SEGMENTS])


def instrument_extras(instrument):
    """(the instrument with the random bases in its tuning and volume, its Extras)."""
    shape = instrument.oscillators
    extras = Extras()
    if shape is None:
        return instrument, extras
    pitch_base = volume_base = 1.0
    for effect in shape.effects:
        if isinstance(effect, oscillators.RandomEffect) and effect.base > 0:
            if effect.target == oscillators.TARGET_PITCH:
                pitch_base *= effect.base
                extras.pitch_range += effect.range / effect.base
            elif effect.target == oscillators.TARGET_VOLUME:
                volume_base *= effect.base
                extras.volume_range += effect.range / effect.base
    for slot in shape.slots:
        if slot.target == oscillators.TARGET_PITCH:
            extras.attack = table_segments(slot.attack, slot)
            extras.release = table_segments(slot.release, slot)
            break
    baked = dataclasses.replace(instrument, tune=instrument.tune * pitch_base,
                                volume=max(0, round(instrument.volume * volume_base)))
    return baked, extras


def sdk_bank(bank):
    """for_sdk(), keeping what it drops (see above)."""
    found = {}
    programs = []
    for number, program in enumerate(bank.programs):
        if program is None:
            programs.append(None)
            continue

        def baked(instrument, number=number):
            made, extras = instrument_extras(instrument)
            if extras:
                found[(number, instrument.wave)] = extras
            return made
        programs.append(with_instruments(program, baked))
    written = pysar_for_sdk(dataclasses.replace(bank, programs=programs))
    if found:
        made_extras[id(written)] = (written, found)
    return written


# ##############################################################################################
# # The sequences' own filters                                                                 #
# #                                                                                            #
# # A JAudio track picks a low-pass filter with IIR_CUT_OFF: one of the 128 entries of        #
# # JASCalc's sIIRCutoff (127 is none). Read from a port (2457 sequences, the game's filter,   #
# # which the console's engine gets from the JAudio track) or as a fixed value (68 sounds:    #
# # the "_W" sounds under water, breaking boxes and doors, lasers). pysar-core's player       #
# # reports it (TrackParameter.JAI_IIR_CUTOFF) but its scores have no filter, so the fixed    #
# # ones were lost and those sounds played unfiltered. Here they are kept per score track     #
# # (scored_change replaces scores._jai_change) and written as 0xD8 on the CSEQ track         #
# # (written_track replaces _TrackBuilder.track): its value is the sIIRCutoff index itself,   #
# # as nw4c_seq.c reads it.                                                                    #
# ##############################################################################################
FILTER_OFF = 127
pysar_jai_change = scores._jai_change
pysar_track = seq_writing._TrackBuilder.track
pysar_lanes = seq_writing._lanes
track_filters = {}  # JAudio track number -> {tick: sIIRCutoff index}
lane_numbers = {}   # id(score track being written) -> its JAudio track number (seq_writing._lanes)
fixed_filters = [False]  # the sound being converted sets a filter of its own


def has_fixed_filters(source, sound):
    """True when the sound sets a fixed IIR_CUT_OFF. Every sound's common start also sets one
    from a register (port 10, the game's filter): the transcription sees it at 127 (none), so
    only the fixed ones become commands; on the console the engine applies the game's filter
    from the JAudio track itself, the strongest of the two."""
    found = instructions(source, sound, JaiOpcode.IIR_CUT_OFF)
    return any(isinstance(command.operands[0], int) for command in found)


def scored_change(score, event, language):
    pysar_jai_change(score, event, language)
    if event.parameter is TrackParameter.JAI_IIR_CUTOFF and fixed_filters[0]:
        track_filters.setdefault(event.track, {})[event.tick] = min(max(event.value, 0), FILTER_OFF)


def numbered_lanes(score, notes):
    lanes = pysar_lanes(score, notes)
    for number, track, _ in lanes:
        lane_numbers[id(track)] = number
    return lanes


def written_track(self, track, notes):
    pysar_track(self, track, notes)
    changes = track_filters.get(lane_numbers.get(id(track)), {})
    last = FILTER_OFF
    for tick in sorted(changes):
        if changes[tick] != last:
            last = changes[tick]
            self.add(tick, Simple(opcode=Opcode.LPF_CUTOFF, argument=last))


transcribed_once = porting.ported_to_seq


def ported_to_seq(source, old, target, label):
    made_extras.clear()
    track_filters.clear()
    lane_numbers.clear()
    fixed_filters[0] = has_fixed_filters(source, old)
    port = (
        ported_in_cases(source, old, target, label)
        or ported_linear(source, old, target, label)
        or transcribed_once(source, old, target, label)
    )
    chosen_extras.clear()
    if port is not None and id(port.bank) in made_extras:
        chosen_extras.update(made_extras[id(port.bank)][1])
    made_extras.clear()
    return port


# ##############################################################################################
# # The ME instruments                                                                         #
# #                                                                                            #
# # The ME melodies (RhythmLib/AudMeTrack.cpp: the notes over the planets, the talk melodies)  #
# # are not sounds of SMR.szs: AudioRes/Info/JaiMe.arc holds their own sequences, which play   #
# # single notes on instruments of JAudio's banks (JASBank::noteOn with the track's bank and   #
# # program). defaultme.bme uses the 14 instruments of ME_INSTRUMENTS and no other (counted    #
# # by reading every ME sequence with AudMeSeqParser's command table; programs 0xF0 and up,  #
# # the oscillator voices of OverwriteJAudio.cpp, are never used).                             #
# #                                                                                            #
# # They go into one bank of their own, programs numbered in ME_INSTRUMENTS order, carried by  #
# # ME_BANK_SOUND, a sequence sound never played: the console's engine finds the bank         #
# # through that sound's name and plays the ME notes on it (bank 0 = program 0, and so on).    #
# # The instruments keep what a CBNK cannot hold, like every other bank (Galaxy.jaudio).       #
# ##############################################################################################
ME_BANK_SOUND = "GALAXY_ME_INSTRUMENTS"
ME_INSTRUMENTS = (  # (JAudio bank, program), in the order of the ME bank's programs
    (0, 0x06), (0, 0x08), (0, 0x09), (0, 0x0A), (0, 0x0C), (0, 0x10),
    (9, 0x01), (9, 0x02), (9, 0x03), (9, 0x04),
    (64, 0x0A), (64, 0x3E),
    (72, 0x0B), (72, 0x36),
)


def add_me_bank(source, target, bank_extras):
    """Add ME_BANK_SOUND with the ME instruments' bank. Its extras go to bank_extras."""
    old = next(sound for sound in source.sounds if isinstance(sound, SequenceSound))
    made_extras.clear()
    bank = sdk_bank(merged_bank(banks_of(source, old), list(ME_INSTRUMENTS)))
    found = made_extras.get(id(bank), (None, {}))[1]
    made_extras.clear()

    # Never played: the engine plays the ME notes itself (nw4cNoteOn). Its sequence names every
    # program with a transpose from a variable, which the console's wave walker counts as every
    # key (nw4c_waves.c), so the loader keeps all the ME waves in memory with the sound.
    dialect = DIALECTS[target.family]
    commands = []
    for program in range(len(bank.programs)):
        commands += [Simple(opcode=Opcode.PRG, argument=program),
                     Simple(opcode=Opcode.TRANSPOSE, argument=Variable(0)),
                     Note(key=60, velocity=127, length=1)]
    commands.append(Simple(opcode=Opcode.FIN))
    code = Sequence(commands, {ME_BANK_SOUND: commands[0]}, dialect)
    settings = making.common_settings(old, target, SequenceSound)
    settings["volume"] = making.MAX_VOLUME
    with target.history.edit("Add the ME instruments"):
        new = sequence_pasting.paste_one_bank(target, old, code, ME_BANK_SOUND, bank, settings, Encoding())
        if new is None:
            raise RuntimeError("the ME instruments' bank could not be written")
        new.sound.name = ME_BANK_SOUND
        new.sound.player = fitting_player(target, SequenceSound, None, 1) or target.players[0]
        target.add(new.sound)
    if found:
        bank_extras.append((new.sound.banks[0], found))
    return len(bank.programs)


def write_extras(archive, bank_extras, path):
    """Galaxy.jaudio: "GJIX", version, count, then per entry (sorted): bank number, program,
    wave (u16 each), attack and release segment counts (u8 each), pitch and volume range (f32),
    SEGMENTS attack segments and SEGMENTS release segments of (curve u8, 3 bytes padding,
    seconds f32, ratio f32). Little-endian, as the console reads it."""
    import struct
    numbers = {id(bank): number for number, bank in enumerate(archive.banks)}
    entries = []
    for bank, extras in bank_extras:
        number = numbers.get(id(bank))
        if number is None:
            continue
        for (program, wave), e in extras.items():
            entries.append((number, program, wave, e))
    entries.sort(key=lambda entry: entry[:3])
    data = bytearray(EXTRAS_MAGIC + struct.pack("<II", EXTRAS_VERSION, len(entries)))
    for number, program, wave, e in entries:
        data += struct.pack("<HHHBBff", number, program, wave, len(e.attack), len(e.release), e.pitch_range, e.volume_range)
        for segments in (e.attack, e.release):
            for i in range(SEGMENTS):
                curve, seconds, ratio = segments[i] if i < len(segments) else (0, 0.0, 0.0)
                data += struct.pack("<B3xff", curve, seconds, ratio)
    Path(path).write_bytes(bytes(data))
    return len(entries)


# ##############################################################################################
# # The converted folder and its version                                                       #
# #                                                                                            #
# # convert_into() is what the builder and the converter's --nw4c-audio run. The folder gets   #
# # STAMP last, naming this script's OUTPUT_VERSION and pysar-core's version: a folder with    #
# # the same stamp is kept as it is (the conversion takes about ten minutes), any other is     #
# # emptied and converted again. Raise OUTPUT_VERSION whenever the files come out different.  #
# ##############################################################################################
OUTPUT_VERSION = 6  # 2: releases fitted to the heard fall; 3: glides between tied notes; 4: Galaxy.jaudio;
                    # 5: the ME instruments' bank (GALAXY_ME_INSTRUMENTS)
                    # 6: port 11 values up to 36 (widen_level_search, the rainbow notes)
STAMP = "converted.txt"


def stamp_text():
    return f"nw4c_audio.py output {OUTPUT_VERSION}, pysar-core {pysar_core.__version__}\n"


def up_to_date(out):
    stamp = Path(out) / STAMP
    return stamp.is_file() and stamp.read_text(encoding="utf-8") == stamp_text()


def convert_into(audio_res, out, progress=None):
    """Convert into out unless it is up to date. progress(done, total, name) follows the sounds.
    Returns False when the folder was already up to date."""
    out = Path(out)
    if up_to_date(out):
        return False
    if out.exists():
        shutil.rmtree(out)
    convert(audio_res, out, progress=progress)
    (out / STAMP).write_text(stamp_text(), encoding="utf-8")
    return True


# pysar-core tries port 11 values 0 to 15 only (profiles.py, "Level", search=16). The rainbow
# notes' SE_SY_FLOWER_GET_COMBO writes 5 to 36 there (NoteCounter.cpp, AudSoundObject_Kawamura.cpp
# clamps to 36), so from the 12th note every note played the port-0 part. 37 tries cover the
# game's clamp and stay under pysar's 48 per sound (ports.MOST_TRIES).
LEVEL_PORT_SEARCH = 37


def widen_level_search():
    for rule in profiles.SUPER_MARIO_GALAXY.port_presets:
        if rule.name == "Level" and rule.reads == frozenset({11}):
            object.__setattr__(rule, "search", LEVEL_PORT_SEARCH)  # the rule is a frozen dataclass
            return
    raise RuntimeError("pysar-core has no Level rule for port 11, check widen_level_search()")


def convert(audio_res, out, limit=None, names=None, progress=None):
    audio_res = Path(audio_res)
    out = Path(out)
    if pysar_core.__version__ != PYSAR_CORE_VERSION:
        print(f"warning: pysar-core {pysar_core.__version__}, this script was checked with {PYSAR_CORE_VERSION}")

    source = pysar_core.open_archive(audio_res / "SMR.szs").model
    workspace = Workspace()
    target = workspace.new(Target.newest(Platform.THREE_DS, None))
    new_wave_archive(target, SHARED_WAVES)
    porting.ported_to_seq = ported_to_seq  # pasting/remaking.py calls it through the module
    oscillators._release = instrument_release  # close_envelope() calls it through the module
    scores.seq_envelope = sequence_envelope  # scores.py imported it by name
    seq_writing._TrackBuilder._note = tied_note
    porting.for_sdk = sdk_bank  # porting.py imported it by name
    scores._jai_change = scored_change  # score_of() calls it through the module
    seq_writing._TrackBuilder.track = written_track
    seq_writing._lanes = numbered_lanes  # seq_code() calls it through the module
    widen_level_search()

    notes = []
    bank_extras = []
    print(f"Pasting {len(names) if names else limit or len(source.sounds)} sounds", flush=True)
    paste_all(source, target, notes.append, limit, names, progress, bank_extras)
    print(f"{len(steered)} sounds steered by ports or random choices, {sum(steered.values())} parts", flush=True)
    programs = add_me_bank(source, target, bank_extras)
    print(f"{ME_BANK_SOUND}: {programs} ME instruments", flush=True)
    print("Merging the wave archives", flush=True)
    waves = merge_waves(target, bank_extras)

    out.mkdir(parents=True, exist_ok=True)
    workspace.save(target, out / "Galaxy.bcsar")
    print(f"Galaxy.bcsar: {len(target.sounds)} sounds, {len(target.banks)} banks, {waves} waves, "
          f"{len(target.wave_archives)} wave archive(s)")
    entries = write_extras(target, bank_extras, out / EXTRAS_FILE)
    print(f"{EXTRAS_FILE}: {entries} instruments with random pitch or volume or a pitch table, "
          f"in {len(bank_extras)} sounds")
    for note in notes:
        print(f"  note: {note}")


def main():
    parser = argparse.ArgumentParser(description="Convert Super Mario Galaxy's audio to the 3DS formats.")
    parser.add_argument("audio_res", help="the game's files/AudioRes folder")
    parser.add_argument("out", help="output folder (Galaxy.bcsar and stream/)")
    parser.add_argument("--sounds", type=int, help="convert only the first N sounds (quick checks)")
    parser.add_argument("--names", nargs="+", help="convert only these sounds (quick checks)")
    args = parser.parse_args()
    convert(args.audio_res, args.out, args.sounds, args.names)


if __name__ == "__main__":
    sys.exit(main())
