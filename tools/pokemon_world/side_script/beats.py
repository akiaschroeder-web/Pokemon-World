# Building blocks of the side stories' script (see paldea_ending.py).
from dataclasses import dataclass, field


@dataclass
class N:            # stage direction (and effects): doc only
    text: str


@dataclass
class T:            # one message: T("Label", ("SPEAKER", "text"), ...); speaker None = narration; an N(...) among the
                    # lines is movement between text boxes and splits the message (<label>_2, _3, ...)
    label: str
    lines: tuple

    def __init__(self, label, *lines):
        self.label, self.lines = label, lines


@dataclass
class B:            # a battle: who (class and name, doc only) and three messages, labels <name>_Intro/_Defeat/_After
    name: str
    trainer: str
    who: str
    intro: str
    defeat: str
    after: str


@dataclass
class Scene:
    title: str
    where: str
    beats: list = field(default_factory=list)
