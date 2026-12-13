"""Pokémon World: Black 2's Join Avenue (later Unova), for src/bw_cmds_h.inc.

Black 2's own text (a/0/0/3 file 609: the avenue's 2200 lines) gives the fans' names, the shops' names, the
visitors' phrases and dreams and the shop owners' lines. Its numbers live in the avenue's overlays (58/59),
which we haven't decoded; these tables are Bulbapedia's ("Join Avenue": NPC fans, phrases for
recommendations, souvenirs, avenue and shop ranks, each shop type's services and prices). The fans' looks:
Black 2's overworld sprites of their trainer classes (as its trainers on the routes use them).

Writes src/data/b2_join.h and data/unova2_join.s.
Run: GAME=b2 python3 tools/pokemon_world/bw/b2_join.py (reads the Black 2 ROM in ~/roms/b2).
"""
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
os.environ['GAME'] = 'b2'
import import_bw as I  # noqa: E402
import scripts  # noqa: E402
import trainers as T  # noqa: E402
import vmdata  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))

# shop types in Black 2's order (file 609 280-287)
RAFFLE, SALON, MARKET, FLORIST, DOJO, NURSERY, ANTIQUE, CAFE = range(8)
TYPES = {'Raffle Shop': RAFFLE, 'Beauty Salon': SALON, 'Market': MARKET, 'Flower Shop': FLORIST, 'Dojo': DOJO,
         'Nursery': NURSERY, 'Antique Shop': ANTIQUE, 'Café': CAFE}

# trainer class -> Black 2 overworld object code (its route trainers' sprites), female
CLASS_OBJ = {'Youngster': (11, 0), 'Lass': (15, 1), 'Ace Trainer♂': (30, 0), 'Ace Trainer♀': (31, 1),
             'Scientist♂': (73, 0), 'Scientist♀': (74, 1), 'Hiker': (64, 0), 'Pokémon Ranger♂': (36, 0),
             'Pokémon Ranger♀': (37, 1), 'Pokémon Breeder♂': (34, 0), 'Pokémon Breeder♀': (35, 1),
             'Parasol Lady': (84, 1), 'Roughneck': (61, 0), 'Nurse': (51, 1), 'Preschooler♂': (154, 0),
             'Preschooler♀': (153, 1)}

# Bulbapedia's NPC fans: class, name, shop (variant A-D; '' none). Janus (the first visitor) is the
# runtime's: his shop follows the player's trainer id (mod 7). Jaclyn .. Josie open a Nursery instead
# once it's unlocked (the last field).
FANS = '''Pokémon Ranger♀|Alibena|Raffle Shop
Pokémon Breeder♂|Anton|Raffle Shop
Pokémon Ranger♂|Arhippa|Raffle Shop
Pokémon Breeder♀|Asta|Raffle Shop
Ace Trainer♀|Jannis|Raffle Shop
Ace Trainer♂|Jephew|Raffle Shop
Ace Trainer♂|Assar|Beauty Salon A
Youngster|Axel|Beauty Salon A
Scientist♂|Julian|Beauty Salon A
Ace Trainer♀|Alwyn|Beauty Salon B
Lass|Assunta|Beauty Salon B
Scientist♀|Janette|Beauty Salon B
Hiker|Alpi|Dojo A
Pokémon Ranger♂|Jonas|Dojo A
Scientist♀|Anneli|Dojo B
Parasol Lady|Anelma|Dojo C
Pokémon Ranger♀|Jenna|Dojo C
Scientist♂|Anselmi|Dojo D
Roughneck|Justan|Market A
Nurse|Jeanne|Market B
Preschooler♂|Joelle|Market C
Preschooler♂|Jule|Market C
Preschooler♀|Judith|Market D
Preschooler♀|Julie|Market D
Nurse|Ainikki|Flower Shop A
Preschooler♀|Armina|Flower Shop B
Pokémon Breeder♀|Joan|Flower Shop B
Preschooler♂|Arpo|Flower Shop C
Pokémon Breeder♂|Joakim|Flower Shop C
Roughneck|Aleron|Flower Shop D
Pokémon Breeder♂|Amando|Antique Shop A
Hiker|Julio|Antique Shop A
Pokémon Ranger♂|Atilio|Antique Shop B
Pokémon Breeder♀|Agata|Antique Shop C
Parasol Lady|Jane|Antique Shop C
Pokémon Ranger♀|Annetta|Antique Shop D
Ace Trainer♀|Antonie|Café A
Youngster|Artos|Café A
Lass|Jocelyn|Café A
Lass|Alena|Café B
Ace Trainer♂|Azzo|Café B
Youngster|Jasper|Café B
Scientist♀|Jaclyn|Raffle Shop|N
Scientist♂|Jacorey|Café A|N
Hiker|Jaylen|Beauty Salon A|N
Nurse|Jess|Dojo A|N
Roughneck|Jimbo|Beauty Salon A|N
Parasol Lady|Josie|Dojo A|N
Youngster|Janus|Raffle Shop'''

# phrases for recommendations: text, shops (R S D M F A C N, Bulbapedia's column order), points.
# The special ones (any shop, a clerk's sex) by their own codes: * any, f a woman's, m a man's
PHRASES = '''I want to feel excited!|R|150
I want to get excited about something!|R|150
Is there a place where I can warm up?|RD|150
Is there any place where boys will be thrilled?|RDMA|150
I want to go to a flashy shop.|RM|150
I want to win prizes.|RA|150
Is there a place where I can test my intuition?|RA|150
Is there a place where I can be less stressed?|RDFC|150
I want to make my Pokémon more beautiful.|S|150
I want to find a service that makes my Pokémon great!|SDCN|75
I want to go to a place where Pokémon are.|SDCN|150
Is there a place where I can relax?|SFCN|150
I want to go to a cute shop.|SN|150
I want to see the craftsmanship of a person in a shop.|SCN|150
Is there any place where girls will be thrilled?|SFCN|150
I want to go to a shop with a cool and mature look.|DA|150
I want to train my Pokémon to make it strong.|D|75
I want to buy a lot of items that only Trainers can use!|M|75
I want to go shopping!|MFA|75
Is there a place where I can enjoy window shopping?|MFA|150
I want to get a good deal.|RMA|150
I want to buy some delicious Berries!|F|75
I want to get Berries.|F|75
Is there a place where I can lounge around?|FAC|150
I want to go to a shop with a country look.|FC|150
I want to find a rare treasure.|A|75
I want my Pokémon to eat a delicious meal.|C|75
I want to hatch an Egg.|N|150
It's a wonderful avenue! Please take me to a shop you recommend!|*|37
Take me somewhere! Anywhere!|*|90
Now, where do you think I want to go?|*|45
I want to wander around the avenue. If there is a shop with a female clerk, I want to go there.|f|75
I want to wander around the avenue. If there is a shop with a male clerk, I want to go there.|m|75'''
COLS = {'R': RAFFLE, 'S': SALON, 'D': DOJO, 'M': MARKET, 'F': FLORIST, 'A': ANTIQUE, 'C': CAFE, 'N': NURSERY}

# services: rank range, name, what, price, variants (A-D). What: item:<name>[:qty], friend:<n>[:stat:ev],
# level:<n>, ev:<stat>:<n>, raffle, appraise:<group>, warm:<lv>
STATS = {'HP': 0, 'Attack': 1, 'Defense': 2, 'Sp. Atk': 3, 'Special Attack': 3, 'Sp. Def': 4,
         'Special Defense': 4, 'Speed': 5}
SERVICES = {
    RAFFLE: '''1-10|Enter the raffle|raffle|0|ABCD''',
    SALON: '''10|Slender Makeup 3|friend:1:0:255|20000|A
10|Calm Makeup 3|friend:1:1:255|20000|A
10|Gentle Makeup 3|friend:1:2:255|20000|A
10|Mellow Makeup 3|friend:1:3:255|20000|B
10|Warm Makeup 3|friend:1:4:255|20000|B
10|Slow Makeup 3|friend:1:5:255|20000|B
9-10|Slender Makeup 2|friend:1:0:100|8000|B
8-10|Calm Makeup 2|friend:1:1:100|8000|B
8-10|Gentle Makeup 2|friend:1:2:100|8000|B
9-10|Mellow Makeup 2|friend:1:3:100|8000|A
8-10|Warm Makeup 2|friend:1:4:100|8000|A
8-10|Slow Makeup 2|friend:1:5:100|8000|A
1-10|Slender Makeup|friend:1:0:50|4000|A
7-10|Slender Makeup|friend:1:0:50|4000|B
3-10|Calm Makeup|friend:1:1:50|4000|A
6-10|Calm Makeup|friend:1:1:50|4000|B
4-10|Gentle Makeup|friend:1:2:50|4000|A
5-10|Gentle Makeup|friend:1:2:50|4000|B
5-10|Mellow Makeup|friend:1:3:50|4000|A
4-10|Mellow Makeup|friend:1:3:50|4000|B
6-10|Warm Makeup|friend:1:4:50|4000|A
3-10|Warm Makeup|friend:1:4:50|4000|B
7-10|Slow Makeup|friend:1:5:50|4000|A
1-10|Slow Makeup|friend:1:5:50|4000|B
1-10|Brushing|friend:10|1000|AB
1-10|Shampoo|friend:20|1500|AB
1-10|Smile Cut|friend:30|2000|AB
2-10|Beauty Cut|friend:40|2500|A
2-10|Royal Cut|friend:50|3000|B''',
    DOJO: '''10|Training Lv. 4|level:4|60000|ABCD
8-10|Training Lv. 3|level:3|45000|ABCD
4-10|Training Lv. 2|level:2|30000|ABCD
1-10|Training Lv. 1|level:1|15000|ABCD
10|HP Lv. 64|ev:0:64|96000|AB
9-10|Attack Lv. 64|ev:1:64|96000|A
10|Defense Lv. 64|ev:2:64|96000|C
9-10|Sp. Atk Lv. 64|ev:3:64|96000|C
10|Sp. Def Lv. 64|ev:4:64|96000|D
9-10|Speed Lv. 64|ev:5:64|96000|BD
8-10|HP Lv. 32|ev:0:32|48000|D
7-10|Attack Lv. 32|ev:1:32|48000|BD
8-10|Defense Lv. 32|ev:2:32|48000|AB
7-10|Sp. Atk Lv. 32|ev:3:32|48000|A
8-10|Sp. Def Lv. 32|ev:4:32|48000|C
7-10|Speed Lv. 32|ev:5:32|48000|C
6-10|HP Lv. 24|ev:0:24|36000|C
5-10|Attack Lv. 24|ev:1:24|36000|C
6-10|Defense Lv. 24|ev:2:24|36000|D
5-10|Sp. Atk Lv. 24|ev:3:24|36000|BD
6-10|Sp. Def Lv. 24|ev:4:24|36000|AB
5-10|Speed Lv. 24|ev:5:24|36000|A
4-10|HP Lv. 16|ev:0:16|26000|AB
4-10|Attack Lv. 16|ev:1:16|26000|A
4-10|Defense Lv. 16|ev:2:16|26000|C
4-10|Sp. Atk Lv. 16|ev:3:16|26000|C
4-10|Sp. Def Lv. 16|ev:4:16|26000|D
4-10|Speed Lv. 16|ev:5:16|26000|BD
3-10|HP Lv. 8|ev:0:8|12000|D
2-10|Attack Lv. 8|ev:1:8|12000|BD
3-10|Defense Lv. 8|ev:2:8|12000|AB
2-10|Sp. Atk Lv. 8|ev:3:8|12000|A
3-10|Sp. Def Lv. 8|ev:4:8|12000|C
2-10|Speed Lv. 8|ev:5:8|12000|C
1-10|HP Lv. 4|ev:0:4|6000|C
1-10|Attack Lv. 4|ev:1:4|6000|C
1-10|Defense Lv. 4|ev:2:4|6000|D
1-10|Sp. Atk Lv. 4|ev:3:4|6000|BD
1-10|Sp. Def Lv. 4|ev:4:4|6000|AB
1-10|Speed Lv. 4|ev:5:4|6000|A''',
    MARKET: '''10|Max Revive|item:Max Revive|5000|ABCD
9-10|PP Up|item:PP Up|12500|ABCD
8-10|Souvenir Set|item:Rage Candy Bar:2|2000|AB
8-10|Souvenir Set|item:Lava Cookie:2|1000|C
8-10|Souvenir Set|item:Old Gateau:2|1000|D
5-10|HP Set|item:HP Up:12|99960|AC
6-10|Attack Set|item:Protein:12|99960|AC
7-10|Defense Set|item:Iron:12|99960|AC
6-10|Sp. Attack Set|item:Calcium:12|99960|BD
7-10|Sp. Defense Set|item:Zinc:12|99960|BD
5-10|Speed Set|item:Carbos:12|99960|BD
4-10|Ether|item:Ether|1500|ABCD
4-10|Battle Set E|item:X Speed:12|3150|A
4-10|Battle Set F|item:X Accuracy:12|8550|B
4|Battle Set G|item:X Sp. Atk:12|3150|C
4-10|Battle Set H|item:X Sp. Def:12|3150|D
3-10|Battle Set A|item:Guard Spec.:12|6300|A
3-10|Battle Set B|item:Dire Hit:12|5850|B
3-10|Battle Set C|item:X Attack:12|4500|C
3-10|Battle Set D|item:X Defense:12|4950|D
2-10|Honey Set|item:Honey:12|3600|ABCD
4-10|Water Set 4|item:Fresh Water:48|9600|ABCD
3|Water Set 3|item:Fresh Water:36|7200|ABCD
2|Water Set 2|item:Fresh Water:24|4800|ABCD
1|Water Set 1|item:Fresh Water:12|2400|ABCD
7-10|Milk Set 4|item:Moomoo Milk:48|24000|ABCD
5-6|Milk Set 3|item:Moomoo Milk:36|18000|ABCD
3-4|Milk Set 2|item:Moomoo Milk:24|12000|ABCD
1-2|Milk Set 1|item:Moomoo Milk:12|6000|ABCD
10|Medicine Set 4|item:Hyper Potion:48|43200|ABCD
8-9|Medicine Set 3|item:Hyper Potion:36|32400|ABCD
4-7|Medicine Set 2|item:Hyper Potion:24|21600|ABCD
1-3|Medicine Set 1|item:Hyper Potion:12|10800|ABCD
10|Full Heal Set 4|item:Full Heal:48|21600|ABCD
8-9|Full Heal Set 3|item:Full Heal:36|16200|ABCD
4-7|Full Heal Set 2|item:Full Heal:24|10800|ABCD
1-3|Full Heal Set 1|item:Full Heal:12|5400|ABCD
10|Revive Set 4|item:Revive:48|54000|ABCD
8-9|Revive Set 3|item:Revive:36|40500|ABCD
4-7|Revive Set 2|item:Revive:24|27000|ABCD
1-3|Revive Set 1|item:Revive:12|13500|ABCD
10|Repel Set 4|item:Max Repel:48|25200|ABCD
8-9|Repel Set 3|item:Max Repel:36|18900|ABCD
4-7|Repel Set 2|item:Max Repel:24|12600|ABCD
1-3|Repel Set 1|item:Max Repel:12|6300|ABCD''',
    FLORIST: '''10|Pomeg Berry x4|item:Pomeg Berry:4|3000|AB
10|Kelpsy Berry x4|item:Kelpsy Berry:4|3000|AB
10|Hondew Berry x4|item:Hondew Berry:4|3000|CD
10|Grepa Berry x4|item:Grepa Berry:4|3000|CD
9-10|Qualot Berry x4|item:Qualot Berry:4|3000|AB
9-10|Tamato Berry x4|item:Tamato Berry:4|3000|CD
8-10|Liechi Berry x4|item:Liechi Berry:4|2000|A
8-10|Apicot Berry x4|item:Apicot Berry:4|2000|A
8-10|Salac Berry x4|item:Salac Berry:4|2000|B
8-10|Rindo Berry x4|item:Rindo Berry:4|2000|B
8-10|Ganlon Berry x4|item:Ganlon Berry:4|2000|C
8-10|Wacan Berry x4|item:Wacan Berry:4|2000|C
8-10|Petaya Berry x4|item:Petaya Berry:4|2000|D
8-10|Occa Berry x4|item:Occa Berry:4|2000|D
7-10|Passho Berry x4|item:Passho Berry:4|2000|A
7-10|Shuca Berry x4|item:Shuca Berry:4|2000|B
7-10|Kebia Berry x4|item:Kebia Berry:4|2000|C
7-10|Yache Berry x4|item:Yache Berry:4|2000|D
6-10|Chople Berry x4|item:Chople Berry:4|2000|A
6-10|Charti Berry x4|item:Charti Berry:4|2000|B
6-10|Tanga Berry x4|item:Tanga Berry:4|2000|C
6-10|Coba Berry x4|item:Coba Berry:4|2000|D
5-10|Payapa Berry x4|item:Payapa Berry:4|2000|A
5-10|Babiri Berry x4|item:Babiri Berry:4|2000|B
5-10|Colbur Berry x4|item:Colbur Berry:4|2000|C
5-10|Kasib Berry x4|item:Kasib Berry:4|2000|D
4-10|Haban Berry x4|item:Haban Berry:4|2000|A
4-10|Chilan Berry x4|item:Chilan Berry:4|2000|D
4-10|Leppa Berry|item:Leppa Berry|1500|ABCD
4-10|Bluk Berry x4|item:Bluk Berry:4|600|B
4-10|Razz Berry x4|item:Razz Berry:4|600|C
3-10|Lum Berry x4|item:Lum Berry:4|800|ABCD
3-10|Sitrus Berry x4|item:Sitrus Berry:4|800|AB
3-10|Persim Berry x4|item:Persim Berry:4|600|CD
2-10|Aspear Berry x4|item:Aspear Berry:4|600|AB
2-10|Oran Berry x4|item:Oran Berry:4|600|CD
1-10|Chesto Berry x4|item:Chesto Berry:4|600|AB
1-10|Pecha Berry x4|item:Pecha Berry:4|600|AB
1-10|Rawst Berry x4|item:Rawst Berry:4|600|CD
1-10|Cheri Berry x4|item:Cheri Berry:4|600|CD
6-10|Gooey Mulch x4|item:Gooey Mulch:4|1600|A
6-10|Damp Mulch x4|item:Damp Mulch:4|1600|B
6-10|Growth Mulch x4|item:Growth Mulch:4|1600|C
6-10|Stable Mulch x4|item:Stable Mulch:4|1600|D
3-5|Gooey Mulch x2|item:Gooey Mulch:2|800|A
3-5|Damp Mulch x2|item:Damp Mulch:2|800|B
3-5|Growth Mulch x2|item:Growth Mulch:2|800|C
3-5|Stable Mulch x2|item:Stable Mulch:2|800|D
1-2|Gooey Mulch|item:Gooey Mulch|400|A
1-2|Damp Mulch|item:Damp Mulch|400|B
1-2|Growth Mulch|item:Growth Mulch|400|C
1-2|Stable Mulch|item:Stable Mulch|400|D''',
    ANTIQUE: '''9-10|Chunk S Rank|appraise:0|2000|ABCD
6-10|Chunk A Rank|appraise:0|1500|ABCD
3-10|Chunk B Rank|appraise:0|750|ABCD
1-10|Chunk C Rank|appraise:0|500|ABCD
10|Polished Rock|appraise:1|600|ABCD
8-10|Rough Rock|appraise:1|500|ABCD
7-10|Rugged Rock|appraise:1|400|ABCD
3-10|Jagged Rock|appraise:1|300|ABCD
10|Small Box|appraise:2|750|ABCD
7-10|Ordinary Box|appraise:2|650|ABCD
4-10|Big Box|appraise:2|450|ABCD
1-10|Super Big Box|appraise:2|350|ABCD
10|Dusty Stone|appraise:3|500|ABCD
8-10|Dingy Stone|appraise:3|400|ABCD
5-10|Black Stone|appraise:3|300|ABCD
2-10|Dirty Stone|appraise:3|200|ABCD''',
    CAFE: '''10|Wonder Dinner|level:8|96000|A
8-10|Wonder Dessert|level:3|45000|A
10|Secret Dish A|ev:0:48|72000|B
9-10|Secret Dish B|ev:1:48|72000|B
8-10|Secret Dish C|ev:2:48|72000|B
10|Secret Dish D|ev:3:48|72000|A
9-10|Secret Dish E|ev:4:48|72000|A
8-10|Secret Dish F|ev:5:48|72000|A
8-10|Power Lunch F|ev:5:20|36000|A
1-10|Power Lunch F|ev:5:20|36000|B
7-10|Power Lunch E|ev:4:20|36000|A
4-10|Power Lunch E|ev:4:20|36000|B
6-10|Power Lunch D|ev:3:20|36000|A
5-10|Power Lunch D|ev:3:20|36000|B
5-10|Power Lunch C|ev:2:20|36000|A
6-10|Power Lunch C|ev:2:20|36000|B
4-10|Power Lunch B|ev:1:20|36000|A
7-10|Power Lunch B|ev:1:20|36000|B
1-10|Power Lunch A|ev:0:20|36000|A
8-10|Power Lunch A|ev:0:20|36000|B
4-10|Friendly Combo|friend:20|2000|AB
3-10|Loyalty Meal|level:1|14000|AB
2-10|Wonder Brunch|level:1|15000|AB
1-10|Friendly Drink|friend:5|500|AB
1-10|Friendly Lunch|friend:10|1000|AB''',
    NURSERY: '''8-10|Warm Lv. 5|warm:5|2500|ABCD
7-10|Warm Lv. 4|warm:4|2200|ABCD
4-10|Warm Lv. 3|warm:3|1800|ABCD
2-10|Warm Lv. 2|warm:2|1200|ABCD
1-10|Warm Lv. 1|warm:1|600|ABCD''',
}
KIND = {'item': 0, 'friend': 1, 'level': 2, 'ev': 3, 'raffle': 4, 'appraise': 5, 'warm': 6}

# the raffle's prizes and their chances (in 1/10000s) per shop rank 1-10
RAFFLE_PRIZES = '''Master Ball|0.0061 0.0122 0.0153 0.0305 0.061 0.0916 0.1221 0.1526 0.1831 0.2136
Rare Candy|0.15 0.31 0.61 0.92 1.22 1.53 2.29 3.05 3.81 4.58
PP Max|1.22 1.37 1.53 1.68 1.83 2.44 3.05 3.66 4.27 4.88
PP Up|1.83 2.14 2.44 2.75 3.36 3.97 4.27 4.58 4.88 5.19
Max Revive|2.14 2.44 2.75 3.05 3.36 3.66 3.97 4.27 4.58 5.49
Max Elixir|2.44 2.75 3.05 3.36 3.66 3.97 4.27 4.58 4.88 5.8
Max Ether|3.97 4.27 4.58 4.88 5.19 5.49 5.8 6.1 6.41 6.71
Ultra Ball|6.1 7.63 9.16 10.68 12.21 13.73 15.26 16.78 18.31 19.84
Full Heal|9.16 12.21 15.26 18.31 21.36 24.41 27.47 30.52 33.57 36.62
Berry Juice|72.99 66.88 60.62 54.35 47.75 40.7 33.5 26.3 19.1 10.67'''

# souvenirs by avenue rank band (1-19, 20-29 .. 90-99, 100): item, chances in % per band
SOUVENIRS = '''Poké Ball|25 25 0 0 0 0 0 0 0 0
Great Ball|0 0 25 25 25 0 0 0 0 0
Ultra Ball|0 0 0 0 0 25 25 25 25 25
Potion|20 0 0 0 0 0 0 0 0 0
Super Potion|0 20 20 0 0 0 0 0 0 0
Hyper Potion|0 0 0 20 20 0 0 0 0 0
Max Potion|0 0 0 0 0 20 20 0 0 0
Full Restore|0 0 0 0 0 0 0 20 20 20
Repel|16 16 15 0 0 0 0 0 0 0
Super Repel|0 0 0 15 15 15 0 0 0 0
Max Repel|0 0 0 0 0 0 15 15 15 15
Fresh Water|11 11 0 0 0 0 0 0 0 0
Soda Pop|0 0 10 10 10 0 0 0 0 0
Lemonade|0 0 0 0 0 10 10 0 0 0
Moomoo Milk|0 0 0 0 0 0 0 10 10 8
Dire Hit|11 11 11 11 9 9 9 9 9 7
Guard Spec.|10 10 10 10 10 10 10 10 10 8
Revive|4 4 5 5 5 5 5 5 5 5
Heart Scale|1 1 2 2 2 2 2 2 2 4
Pearl|1 1 1 1 0 0 0 0 0 0
Pearl String|0 0 0 0 2 2 2 2 2 4
Nugget|1 1 1 1 0 0 0 0 0 0
Big Nugget|0 0 0 0 2 2 2 2 2 4'''
# the souvenir chance (%) by avenue rank: 1-18 below, 19-20 30, 21-30 35, 31-40 40, 41-49 45, 50-59 50, 60+ 55
SOUVENIR_CHANCE = [2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28]
# popularity to the next avenue rank (from rank r to r + 1)
AVENUE_NEXT = {1: 250, 2: 350, 3: 450, 4: 550, 5: 650, 6: 750, 7: 850, 8: 950, 9: 1000}
SHOP_NEXT = [200, 250, 300, 350, 400, 500, 600, 800, 1000]   # shop ranks 1->2 .. 9->10
REPUTATIONS = [(1, 'New Avenue'), (2, 'Fresh Avenue'), (4, 'Average Avenue'), (8, 'Decent Avenue'),
               (9, 'Famous Avenue'), (20, 'Great Avenue'), (30, "People's Avenue"), (40, 'Dream Avenue'),
               (50, 'Terrific Avenue'), (60, 'Celebrity Avenue'), (70, "Unova's Best Avenue"),
               (80, 'Hall of Fame Avenue'), (90, "World's Best Avenue"), (100, 'Magnificent Avenue')]
# an appraisal's finds (ours: Bulbapedia's tables have them as pictures): Hard Stone, else one of these
APPRAISE = [['Nugget', 'Big Nugget', 'Pearl', 'Big Pearl', 'Star Piece', 'Rare Bone', 'Comet Shard'],
            ['Damp Rock', 'Heat Rock', 'Smooth Rock', 'Icy Rock', 'Float Stone', 'Everstone'],
            ['Heart Scale', 'Stardust', 'Star Piece', 'Pearl String', 'Balm Mushroom', 'Relic Gold'],
            ['Fire Stone', 'Water Stone', 'Thunder Stone', 'Leaf Stone', 'Moon Stone', 'Sun Stone',
             'Shiny Stone', 'Dusk Stone', 'Dawn Stone', 'Oval Stone']]


def esc(s):
    """A plain string for .string: our charmap's star is {STAR}"""
    s = ''.join(c for c in s if not 0x100 <= ord(c) < 0x2000)   # Black 2's control codes (a name's place)
    return s.replace('\\', '\\\\').replace('"', '\\"').replace('★', '{STAR}')


def norm(s):
    s = s.replace('\u2019', "'").replace('\u201c', '"').replace('\u201d', '"')
    s = s.replace('\ufffe', ' ')
    s = re.sub('[\x00-\x08\u0100-\u01ff\u3000-\uffff]', '', s)   # Black 2's control codes (a wait at the end)
    return re.sub(r'\s+', ' ', s).strip()


def wrap(s, width=34):
    """our own line breaks for a line Black 2 doesn't have word for word"""
    import textwrap
    lines = textwrap.wrap(s, width)
    return ''.join(l + ('\\n' if k == 0 else '\\l') for k, l in enumerate(lines[:-1])) + lines[-1]


def main():
    os.chdir(ROOT)
    rom = I.Rom(glob.glob(os.path.expanduser('~/roms/b2/*.nds'))[0])
    I.apply_game_names()
    raw = I.decode_text(rom.narc('a/0/0/3')[609])
    plain = [T.plain(T.unpack9(r)) for r in raw]
    script = [scripts.to_script_string(T.unpack9(r)) for r in raw]
    known = vmdata.const_names('include/constants/items.h', 'ITEM_')
    missing = []

    def item(name):
        c = vmdata.item_const(name, known)
        if not c:
            missing.append(name)
        return c or 'ITEM_NONE'

    asm = ['@ Generated by tools/pokemon_world/bw/b2_join.py: Join Avenue\'s text (Pokémon Black 2\'s a/0/0/3\n'
           '@ file 609) and our names for its services.\n\t.section .rodata\n']
    labels = {}

    def string(label, text):
        if label not in labels:
            labels[label] = text
            asm.append('\t.global %s\n%s:\n\t.string "%s$"\n' % (label, label, text))
        return label

    def line609(text):
        """Black 2's own wording of a phrase (its line breaks), else ours."""
        n = norm(text)
        for k, p in enumerate(plain):
            if norm(p) == n:
                return script[k]
        return wrap(esc(text))

    # fans
    by_name = {norm(plain[k]): k for k in range(1980, 2034)}
    fan_rows = []
    for row in FANS.split('\n'):
        f = row.split('|')
        cls, name, shop = f[0], f[1], f[2]
        nursery = len(f) > 3
        variant = 0
        m = re.match(r'(.*) ([ABCD])$', shop)
        if m:
            shop, variant = m.group(1), 'ABCD'.index(m.group(2))
        obj, female = CLASS_OBJ[cls]
        k = by_name[name]
        lab = string('gB2JoinFan_%d' % len(fan_rows), script[k])
        fan_rows.append('    { %s, %d, %d, %d, %d, %d },   // %s\n' % (lab, obj, TYPES[shop], variant, female, nursery, name))
    # phrases
    ph_rows = []
    for k, row in enumerate(PHRASES.split('\n')):
        text, shops, pts = row.split('|')
        mask = 0
        special = 0
        if shops == '*':
            mask = 0xFF
        elif shops in 'fm':
            mask, special = 0xFF, 1 if shops == 'f' else 2
        else:
            for c in shops:
                mask |= 1 << COLS[c]
        ph_rows.append('    { %s, 0x%02X, %d, %d },\n' % (string('gB2JoinPhrase_%d' % k, line609(text)), mask, special, int(pts)))
    # services
    sv_rows, sv_index = [], []
    for t in range(8):
        first = len(sv_rows)
        for row in SERVICES[t].split('\n'):
            rk, name, what, price, var = row.split('|')
            lo, hi = (int(rk), int(rk)) if '-' not in rk else map(int, rk.split('-'))
            w = what.split(':')
            kind, it, qty, stat, amount = KIND[w[0]], 'ITEM_NONE', 1, 0, 0
            if w[0] == 'item':
                it, qty = item(w[1]), int(w[2]) if len(w) > 2 else 1
            elif w[0] == 'friend':
                # friend:<n> friendship + n; the makeups friend:1:<stat>:<ev>: friendship up (Black 2's amount
                # isn't known: ours 10, unverified) and that stat's EVs down by <ev> (qty)
                amount, qty = int(w[1]), 0
                if len(w) > 2:
                    amount, stat, qty = 10, int(w[2]), int(w[3])
            elif w[0] in ('level', 'warm'):
                amount = int(w[1])
            elif w[0] == 'ev':
                stat, amount = int(w[1]), int(w[2])
            elif w[0] == 'appraise':
                amount = int(w[1])
            vm = sum(1 << 'ABCD'.index(c) for c in var)
            lab = string('gB2JoinService_%s' % re.sub(r'\W+', '_', name).strip('_'), esc(name))
            sv_rows.append('    { %s, %s, %d, %d, %d, %d, %d, %d, 0x%X, %d },\n'
                           % (lab, it, qty, kind, stat, amount, lo, hi, vm, int(price)))
        sv_index.append((first, len(sv_rows) - first))
    rp_rows = []
    for row in RAFFLE_PRIZES.split('\n'):
        name, ch = row.split('|')
        rp_rows.append('    { %s, { %s } },\n' % (item(name), ', '.join(str(round(float(c) * 100)) for c in ch.split())))
    so_rows = []
    for row in SOUVENIRS.split('\n'):
        name, ch = row.split('|')
        so_rows.append('    { %s, { %s } },\n' % (item(name), ', '.join(ch.split())))
    ap_rows = ['    { %s },\n' % ', '.join(item(n) for n in g) for g in APPRAISE]
    rep = ''.join('    { %d, %s },\n' % (r, string('gB2JoinRep_%d' % r, esc(n))) for r, n in REPUTATIONS)
    # shop names: prefix / suffix per type and rank band (file 609 289-319: 4 per type, Black 2's type order)
    shop_names = []
    for t in range(8):
        parts = []
        for band in range(3):   # the name's place: Black 2's variable (F000 0100 ...), plain 'Ā\x01\x00'
            pre, _, suf = plain[289 + 4 * t + band].partition('\u0100\x01\x00')
            parts.append((pre, suf))
        shop_names.append(parts)
    sn_rows = []
    for t in range(8):
        cells = []
        for band, (pre, suf) in enumerate(shop_names[t]):
            cells.append('{ %s, %s }' % (string('gB2JoinShopPre_%d_%d' % (t, band), esc(pre)),
                                         string('gB2JoinShopSuf_%d_%d' % (t, band), esc(suf))))
        sn_rows.append('    { %s },\n' % ', '.join(cells))
    types = ''.join('    %s,\n' % string('gB2JoinType_%d' % t, script[280 + t]) for t in range(8))
    dreams = ''.join('    %s,\n' % string('gB2JoinDream_%d' % t, script[1120 + t]) for t in range(8))
    menus = ''.join('    %s,\n' % string('gB2JoinVerb_%d' % t, script[320 + t]) for t in range(8))
    decl = ''.join('extern const u8 %s[];\n' % l for l in labels)
    out = ['// Generated by tools/pokemon_world/bw/b2_join.py: Pokémon Black 2\'s Join Avenue (its fans, the phrases\n'
           '// they ask with, each shop type\'s services, souvenirs, ranks), for src/bw_cmds_h.inc. Do not edit;\n'
           '// edit the script and re-run it.\n\n',
           'enum { B2JOIN_RAFFLE, B2JOIN_SALON, B2JOIN_MARKET, B2JOIN_FLORIST, B2JOIN_DOJO, B2JOIN_NURSERY, B2JOIN_ANTIQUE, B2JOIN_CAFE, B2JOIN_TYPES };\n'
           'enum { B2JOIN_ITEM, B2JOIN_FRIEND, B2JOIN_LEVEL, B2JOIN_EV, B2JOIN_RAFFLE_DRAW, B2JOIN_APPRAISE, B2JOIN_WARM };\n'
           'struct B2JoinFan { const u8 *name; u16 obj; u8 type, variant, female, nursery; };\n'
           'struct B2JoinPhrase { const u8 *text; u8 shops, clerk; u16 points; };\n'
           'struct B2JoinService { const u8 *name; u16 item; u8 qty, kind, stat; u16 amount; u8 rankMin, rankMax, variants; u32 price; };\n'
           'struct B2JoinChance { u16 item; u16 chance[10]; };\n\n', decl,
           '\n#define B2_JOIN_FANS %d\n#define B2_JOIN_JANUS %d\n' % (len(fan_rows), len(fan_rows) - 1),
           'static const struct B2JoinFan sB2JoinFans[] = {\n'] + fan_rows + ['};\n\n',
           'static const struct B2JoinPhrase sB2JoinPhrases[] = {\n'] + ph_rows + ['};\n\n',
           'static const struct B2JoinService sB2JoinServices[] = {\n'] + sv_rows + ['};\n\n',
           'static const u16 sB2JoinServiceIndex[B2JOIN_TYPES][2] = {\n',
           ''.join('    { %d, %d },\n' % x for x in sv_index), '};\n\n',
           'static const struct B2JoinChance sB2JoinRafflePrizes[] = {   // in 1/10000s per shop rank\n'] + rp_rows + ['};\n\n',
           'static const struct B2JoinChance sB2JoinSouvenirs[] = {   // in % per avenue rank band (1-19, 20-29 .. 100)\n'] + so_rows + ['};\n\n',
           'static const u8 sB2JoinSouvenirChance[] = { %s };   // ranks 1-18; then 30, 35 .. 55\n' % ', '.join(map(str, SOUVENIR_CHANCE)),
           'static const u16 sB2JoinAvenueNext[] = { 0, %s };   // ranks 1-9 -> next; 10-20 1000, 21-41 1500, then 2000\n'
           % ', '.join(str(AVENUE_NEXT[r]) for r in range(1, 10)),
           'static const u16 sB2JoinShopNext[] = { %s };   // shop ranks 1-9 -> next\n' % ', '.join(map(str, SHOP_NEXT)),
           'static const u16 sB2JoinAppraise[4][%d] = {\n' % max(len(g) for g in APPRAISE)] + ap_rows + ['};\n',
           'static const u8 sB2JoinAppraiseCount[4] = { %s };\n\n' % ', '.join(str(len(g)) for g in APPRAISE),
           'static const struct { u8 rank; const u8 *name; } sB2JoinReputations[] = {\n', rep, '};\n\n',
           'static const struct { const u8 *pre, *suf; } sB2JoinShopNames[B2JOIN_TYPES][3] = {\n'] + sn_rows + ['};\n\n',
           'static const u8 *const sB2JoinTypeNames[B2JOIN_TYPES] = {\n', types, '};\n\n',
           'static const u8 *const sB2JoinDreams[B2JOIN_TYPES] = {\n', dreams, '};\n\n',
           'static const u8 *const sB2JoinVerbs[B2JOIN_TYPES] = {\n', menus, '};\n']
    with open('src/data/b2_join.h', 'w', encoding='utf-8') as f:
        f.write(''.join(out))
    with open('data/unova2_join.s', 'w', encoding='utf-8') as f:
        f.write(''.join(asm))
    print('join: %d fans, %d phrases, %d services; items not ours: %s' % (len(fan_rows), len(ph_rows), len(sv_rows), sorted(set(missing)) or 'none'))


if __name__ == '__main__':
    main()
