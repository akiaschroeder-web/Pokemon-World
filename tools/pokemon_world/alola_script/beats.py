# Building blocks of the Alola script (see part1.py).
from dataclasses import dataclass, field


@dataclass
class N:            # stage direction: doc only
    text: str


@dataclass
class T:            # one message box sequence: T("Label", ("SPEAKER", "text"), ...)
    label: str
    lines: tuple

    def __init__(self, label, *lines):
        self.label, self.lines = label, lines


@dataclass
class B:            # a battle: three messages, labels <name>_Intro / _Defeat / _After
    name: str
    trainer: str
    intro: str
    defeat: str
    after: str


@dataclass
class Scene:
    title: str
    where: str
    beats: list = field(default_factory=list)
