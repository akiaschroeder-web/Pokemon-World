"""The Kalos update's tile plan as a review page: build/kalos_plan/index.html plus the marked maps.
Run from the repo: python3 tools/pokemon_world/kalos/page.py"""
import html
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = 'build/kalos_plan'
sys.argv = [sys.argv[0], OUT]
sys.path.insert(0, HERE)
import plan  # noqa: E402
plan.main()

E = html.escape
RANKS = 'ZYXWVUTSRQPONMLKJIHGFEDCB'
LEVEL = {r: 45 + round(15 * i / 24) for i, r in enumerate(RANKS)}
NICE = {
    'GoldenrodCity_Hns': 'Goldenrod City', 'GoldenrodCity_UndergroundEntrance_Hns': 'Underground entrances',
    'GoldenrodCity_UndergroundTunnel_Hns': 'Underground (shops tunnel)', 'GoldenrodCity_UndergroundSwitches_Hns': 'Basement: switch room',
    'GoldenrodCity_UndergroundStorage_Hns': 'Basement: warehouse', 'GoldenrodCity_DepartmentStore_1F_Hns': 'Dept. Store 1F',
    'GoldenrodCity_DepartmentStoreBasement_Hns': 'Dept. Store B1F', 'GoldenrodCity_DepartmentStore_6F_Hns': 'Dept. Store 6F',
    'GoldenrodCity_DepartmentStore_7F_Hns': 'Dept. Store roof', 'GoldenrodCity_GameCorner_Hns': 'Game Corner',
    'GoldenrodCity_RadioTower_2F_Hns': 'Radio Tower 2F', 'GoldenrodCity_RadioTower_3F_Hns': 'Radio Tower 3F',
    'GoldenrodCity_RadioTower_4F_Hns': 'Radio Tower 4F', 'GoldenrodCity_RadioTower_5F_Hns': 'Radio Tower 5F',
    'GoldenrodCity_House2_Hns': 'Goldenrod house 2', 'IlexForest_Hns': 'Ilex Forest', 'BurnedTower_1F_Hns': 'Burned Tower',
    'MtMortar_B1F_Hns': 'Mt. Mortar B1F', 'UnionCave_B2F_Hns': 'Union Cave B2F', 'MtSilver_SummitDay_Hns': 'Mt. Silver summit',
}
ROCKET = {('GoldenrodCity_UndergroundSwitches_Hns', 6, 3), ('GoldenrodCity_UndergroundSwitches_Hns', 15, 3),
          ('GoldenrodCity_UndergroundSwitches_Hns', 20, 3), ('GoldenrodCity_UndergroundSwitches_Hns', 28, 13),
          ('GoldenrodCity_UndergroundStorage_Hns', 11, 13), ('GoldenrodCity_UndergroundStorage_Hns', 11, 16)} | {
    (m, x, y) for m, x, y, f, r in plan.ROYALE if 'RadioTower' in m}

GYMS = [  # Johto gym, Kalos leader, type, level, note
    ('Violet City', 'Viola', 'Bug', 55, ''), ('Azalea Town', 'Ramos', 'Grass', 56, 'next to Ilex Forest'),
    ('Goldenrod City', 'Clemont', 'Electric', 57, 'the big city, like Lumiose'),
    ('Ecruteak City', 'Korrina (memory copy)', 'Fighting', 58, 'Shalour\'s Tower of Mastery / the Bell and Burned Towers'),
    ('Olivine City', 'Grant', 'Rock', 60, 'seaside cliffs, like Cyllage'),
    ('Cianwood City', 'Olympia', 'Psychic', 61, 'Cianwood has the Pokéseer'),
    ('Mahogany Town', 'Wulfric', 'Ice', 63, 'ice for ice'), ('Blackthorn City', 'Valerie', 'Fairy', 65, 'fairy against the dragons'),
]
LEAGUE = [('Will\'s room', 'Malva', 'Fire', '(6,6)'), ('Koga\'s room', 'Siebold', 'Water', '(6,6)'),
          ('Bruno\'s room', 'Wikstrom', 'Steel', '(6,6)'), ('Karen\'s room', 'Drasna', 'Dragon', '(6,6)'),
          ('Lance\'s room', 'Diantha (75)', 'Champion', '(6,8)'),
          ('Hall of Fame', 'Calem (Serena if you are Calem), 80s', 'final battle', '(5,4), you enter at (5,12)')]


def fig(mp, cap):
    return ('<figure><img src="%s.png" alt="%s, marked" loading="lazy"><figcaption>%s</figcaption></figure>'
            % (E(mp), E(NICE.get(mp, mp)), cap))


def main():
    rows = []
    for i, (mp, x, y, face, rank) in enumerate(plan.ROYALE):
        note = 'a Team Rocket spot (hidden for good after the Radio Tower)' if (mp, x, y) in ROCKET else ''
        rows.append('<tr><td>%s</td><td class=n>%d</td><td>%s</td><td class=n>(%d,%d)</td><td>%s</td><td>%s</td></tr>'
                    % (rank, LEVEL[rank], E(NICE[mp]), x, y, face, note))
    order = []
    for mp, *_ in plan.ROYALE:
        if mp not in order:
            order.append(mp)
    royale_figs = ''.join(fig(mp, '%s: %s' % (E(NICE[mp]), ', '.join('%s (%d,%d)' % (r, x, y) for m, x, y, f, r in plan.ROYALE if m == mp)))
                          for mp in order if mp != 'GoldenrodCity_Hns')
    cells = json.loads(open(os.path.join(HERE, 'cells.json')).readline())
    crow = ''.join('<tr><td>%s</td><td class=n>%d</td><td>%s</td></tr>' % (
        E(k.replace('_Hns', '').replace('_', ' ')), len(v), ', '.join('(%d,%d)' % tuple(p) for p in v)) for k, v in sorted(cells.items()))
    legend = ''.join(fig(mp, '%s at (%d,%d): %s' % (E(l), x, y, E(n))) for mp, x, y, l, c, n in plan.SPECIAL
                     if l in ('Xerneas', 'Yveltal', 'Volcanion', 'Diancie', 'Magearna', 'Hoopa'))
    gyms = ''.join('<tr><td>%s</td><td>%s</td><td>%s</td><td class=n>%d</td><td>%s</td></tr>' % (E(a), E(b), E(c), d, E(e)) for a, b, c, d, e in GYMS)
    league = ''.join('<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>' % tuple(map(E, r)) for r in LEAGUE)
    page = open(os.path.join(HERE, 'page_template.html')).read()
    page = (page.replace('{{ROYALE_ROWS}}', ''.join(rows)).replace('{{ROYALE_FIGS}}', royale_figs)
            .replace('{{CELL_ROWS}}', crow).replace('{{CELL_MAPS}}', str(len(cells)))
            .replace('{{LEGEND_FIGS}}', legend).replace('{{GYM_ROWS}}', gyms).replace('{{LEAGUE_ROWS}}', league))
    open(os.path.join(OUT, 'index.html'), 'w').write(page)
    print('ok', len(page))


main()
