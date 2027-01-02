"""The game's messages with the 3DS's controls in the place of the Wii Remote's (build_files.py, .bmg).

Only the sentences that name a control change, and by rules on a few words: the rest of each message
stays the disc's. The rules are written in the words of the disc's 3 languages, so those of one
find nothing in the others. The pictures of the buttons are icons of PictureFont (ICONS).
"""

import re
import struct

from binary import be_u16, be_u32

# ##############################################################################################
# # Icons and tags                                                                             #
# #                                                                                            #
# # A tag of the text is one character here, from TAG on, so that a rule can name it. An icon  #
# # is a tag of group 3 with its number. Y takes the number of the Wii Remote's picture, R the #
# # Nunchuk's, which no message of the port shows, and the Circle Pad the Nunchuk stick's.     #
# # L takes that of Z, and B its own (icons.py). START is written in letters: either button    #
# # of the remote's pauses, and so does it.                                                    #
# ##############################################################################################
TAG = 0xF0000
ICONS = {"A": 0, "B": 1, "Y": 3, "R": 4, "CURSOR": 10, "PAD": 15, "MINUS": 23, "PLUS": 24}

# ##############################################################################################
# # The rules                                                                                  #
# #                                                                                            #
# # In order, each on what the ones before left. In the words looked for, a blank stands for   #
# # any blanks, line breaks and colours. In the new ones | is a line break, {1} the colour 1   #
# # and {0} the text's own.                                                                    #
# ##############################################################################################
SENTENCES = [
    # English
    ("{MINUS} or {PLUS}", "START"),
    ("shake {Y} when you feel it rumble to", "press {0}{Y} when|you {1}catch a gust {0}to"),
    ("Point at the screen with {Y} .", "Point with the Touch Screen."),
    ("Point at the screen .", "Point with the Touch Screen."),
    ("Point your {Y} at the screen .", "Keep {PAD} right in the center."),
    ("Aim your {Y} at the screen, and point your {CURSOR} at them to",
     "Simply slide a finger across the|{3}Touch Screen{0}, and {1}point {0}your {CURSOR} at|them to"),
    ("Now, point {Y} at the screen , and collect as many Star Bits as",
     "Now, slide a finger across the {3}Touch|Screen{0}, and collect as many {1}Star|Bits {0}as"),
    (", point your {Y}, and move over them with", ", use the|{3}Touch Screen{0}, and move over them|with"),
    ("twist {Y}", "tilt {0}{PAD}"),
    ("tilt {Y}", "tilt {0}{PAD}"),
    ("Tilt {Y}", "Tilt {0}{PAD}"),
    ("hold {Y} straight up", "keep {PAD}|right in the center"),
    ("Once you're on, hold up your {Y} !", "Once you're|on, {1}keep your balance{0}!"),
    ("tilt up on {Y} !", "keep|your balance{0}!"),
    ("hold your {Y} straight up !", "{1}keep|your balance{0}!"),
    # French
    ("reposer, appuie sur {MINUS} ou {PLUS}", "reposer,|appuie sur START"),
    ("{MINUS} ou {PLUS} pour", "|START pour"),
    ("{MINUS} ou {PLUS}", "START"),
    ("Secoue la {Y} quand elle vibre pour voler", "Appuie {0}sur {Y} quand une {1}rafale|{0}t'emporte pour {1}voler"),
    ("secouer la {Y} pour voler encore plus", "appuyer {0}sur {Y} pour voler|encore plus"),
    ("Vise l'écran avec la {Y} et pointe -les avec le {CURSOR} pour les ramasser",
     "Glisse un doigt sur l'{3}écran tactile{0}|et {1}pointe{0}-les avec le {CURSOR} pour les|ramasser"),
    ("Pointe la {Y} sur l'écran .", "Garde le {PAD} bien au centre."),
    ("prends la {Y} et fais-la pivoter vers la gauche à", "|{1}incline le {0}{PAD} {1}vers la gauche {0}à"),
    ("prends la {Y} et fais-la pivoter vers la", "|{1}incline le {0}{PAD} {1}vers la"),
    ("tiens la {Y} verticalement pour te déplacer . Tu peux sauter",
     "incline le {0}{PAD}|{1}pour te déplacer{0}. Tu peux|{1}sauter"),
    ("Ensuite, tiens la {Y} verticalement", "Ensuite, {1}garde|le {0}{PAD} {1}bien au centre"),
    ("et tiens la {Y} verticalement !", "et|{1}garde bien l'équilibre{0}!"),
    ("tiens la {Y} verticalement !", "garde bien|l'équilibre{0}!"),
    ("incline la {Y}", "incline {0}le {PAD}"),
    ("Incline la {Y}", "Incline {0}le {PAD}"),
    ("inclinant la {Y}", "inclinant le {0}{PAD}"),
    ("pointer la {Y} vers l' écran et ramasse autant d' Éclats d'Étoiles que",
     "glisser un doigt sur|l'{3}écran tactile {0}et ramasse autant|d'{1}Éclats d'Étoiles {0}que"),
    ("Pointez l'écran avec la {Y} .", "Pointez avec l'écran tactile."),
    ("Pointez l'écran .", "Pointez avec l'écran tactile."),
    ("pointe la {Y} vers le téléviseur et", "glisse un doigt sur|l'{3}écran tactile {0}et"),
    ("au bouton RESET", "au bouton HOME"),
    # Spanish
    ("{MINUS} o {PLUS} para", "START|para"),
    ("{MINUS} o {PLUS}", "START"),
    ("Agita {Y} cuando sientas que vibra para", "Oprime {0}{Y} cuando te {1}lleve el viento|para"),
    ("Agita {Y} cuando estés sujetando una Flotaflor",
     "Oprime {0}{Y} cuando estés sujetando|una {5}Flotaflor"),
    ("Apunta con {Y} a la pantalla y dirige", "Desliza un dedo por la {3}pantalla|táctil {0}y {1}dirige"),
    ("Apunta con {Y} a la pantalla .", "Mantén {PAD} bien en el centro."),
    ("Apunta a la pantalla con {Y} .", "Apunta con la pantalla táctil."),
    ("Apunta a la pantalla .", "Apunta con la pantalla táctil."),
    ("gira {Y} a la izquierda", "inclina {0}{PAD} {1}a|la izquierda"),
    ("gira {Y} hacia", "{1}inclina {0}{PAD}|{1}hacia"),
    ("sujeta {Y} en posición vertical e inclínalo para", "mantén el equilibrio|{0}e {1}inclina {0}{PAD} {1}para"),
    ("Ahora, sujeta {Y} en posición vertical", "Ahora,|{1}mantén {0}{PAD} {1}bien en el centro"),
    ("sujeta {Y} en posición vertical !", "mantén {0}el equilibrio!"),
    ("inclina {Y}", "inclina {0}{PAD}"),
    ("Inclina {Y}", "Inclina {0}{PAD}"),
    ("¡Apunta a la pantalla con {Y} y recoge", "¡Usa la {3}pantalla táctil|{0}y recoge"),
    ("apunta con tu {Y} y muévelos con", "usa la {3}pantalla táctil|{0}y tócalos con"),
    ("Botón RESET", "Botón HOME"),
]

# The shaken remote, as it is told everywhere else: the verb changes, what is around it stays.
VERBS = [
    ("shake( ){Y}", r"press\1{Y}"),
    ("Shake( ){Y}", r"Press\1{Y}"),
    ("Secoue( )la( ){Y}", r"Appuie\1sur\2{Y}"),
    ("secoue( )la( ){Y}", r"appuie\1sur\2{Y}"),
    ("Secouez( )la( ){Y}", r"Appuyez\1sur\2{Y}"),
    ("secouant( )la( ){Y}", r"appuyant\1sur\2{Y}"),
    ("Agita( ){Y}", r"Oprime\1{Y}"),
    ("agita( ){Y}", r"oprime\1{Y}"),
    ("agitas( ){Y}", r"oprimes\1{Y}"),
]


# ##############################################################################################
# # Reading and writing the text                                                               #
# ##############################################################################################
def _read(buf, pos, tags):
    out = []
    while (char := be_u16(buf, pos)) != 0:
        if char == 0x1A:
            size = buf[pos + 2]
            out.append(chr(TAG + tags.setdefault(bytes(buf[pos + 2:pos + size]), len(tags))))
            pos += size
        else:
            out.append(chr(char))
            pos += 2
    return "".join(out)


def _write(text, tags):
    names = list(tags)
    return b"".join(b"\0\x1A" + names[ord(c) - TAG] if ord(c) >= TAG else struct.pack(">H", ord(c))
                    for c in text) + b"\0\0"


def _compile(tags):
    """The rules for the tags of a file."""
    def char(tag):
        return chr(TAG + tags.setdefault(tag, len(tags)))

    icons = {name: char(bytes((6, 3, 0, n))) for name, n in ICONS.items()}
    colours = {str(n): char(bytes((8, 255, 0, 0, n, 0))) for n in range(7)}
    blank = "[ \n" + "".join(chr(TAG + n) for tag, n in tags.items() if tag[1] == 255) + "]*"

    def pattern(words):
        return re.compile(re.escape(words).replace(r"\ ", blank).replace(r"\{", "{").replace(r"\}", "}")
                          .replace(r"\(", "(").replace(r"\)", ")").format(**icons))

    def sentence(words):
        return re.sub(r"\{(\w+)\}", lambda m: {**icons, **colours}[m[1]], words.replace("|", "\n"))

    rules = [(pattern(old), lambda _, new=sentence(new): new) for old, new in SENTENCES]
    return rules + [(pattern(old), new.format(**icons)) for old, new in VERBS], icons


def adapt_text(text, rules, icons):
    # B shoots Star Bits with R (platform/3ds/rvl/kpad.cpp). It stays B as "Back" and with A.
    if icons["A"] not in text and not text.startswith(icons["B"]):
        text = text.replace(icons["B"], icons["R"])
    for old, new in rules:
        text = old.sub(new, text)
    return text


def adapt(data):
    """The message file with the texts of the 3DS. The text block is written again, the others stay."""
    blocks, pos = [], 0x20
    while pos + 8 <= len(data) and len(blocks) < be_u32(data, 0x0C):
        size = be_u32(data, pos + 4)
        blocks.append([bytes(data[pos:pos + 4]), bytearray(data[pos + 8:pos + size])])
        pos += size
    found = dict((kind, body) for kind, body in blocks)
    info, old = found[b"INF1"], found[b"DAT1"]
    count, item = be_u16(info, 0), be_u16(info, 2)
    tags = {}
    offsets = [be_u32(info, 8 + i * item) for i in range(count)]
    texts = {offset: _read(old, offset, tags) for offset in set(offsets)}
    rules, icons = _compile(tags)
    new, places = bytearray(2), {}
    for offset in sorted(texts):
        places[offset] = len(new) if texts[offset] else 0
        if texts[offset]:
            new += _write(adapt_text(texts[offset], rules, icons), tags)
    new += b"\0" * (-(len(new) + 8) % 32)
    for i, offset in enumerate(offsets):
        struct.pack_into(">I", info, 8 + i * item, places[offset])
    found[b"DAT1"][:] = new
    out = bytearray(data[:0x20])
    for kind, body in blocks:
        out += kind + struct.pack(">I", len(body) + 8) + body
    # The size in the header does not count the last blocks.
    struct.pack_into(">I", out, 8, be_u32(data, 8) + len(out) - len(data))
    return bytes(out)
