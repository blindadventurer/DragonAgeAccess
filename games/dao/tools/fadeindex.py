# Fade guide index for the Circle Tower Fade (Broken Circle), written to games\dao\data\fade.txt.
#
# From the game files (extract first with rimx.py into games\dao\work\fade, see NOTEBOOK.md):
#   H  deadly fire walls: the polygons of the triggers cir300tr_firey_death and
#      cir340tr_fire_blocker (.are TriggerList Geometry, relative to the trigger's position).
#      The path grid does not show them; a walk through one killed the hero twice
#      (log 2026-11-25 04:34-04:35, Darkspawn Invasion).
#   T  passage destinations: a placeable tagged X (mouse hole, spirit door, golem-free
#      jump, stairs, Fade portal) puts the party at the waypoint tagged X of the same
#      area (proven 2026-11-25 04:39: mouse hole cir310wp_mouse_1_a at (8.2,-33.6) put
#      the hero at (1.56,-33.52), its waypoint is at (1.6,-33.5)).
#   F  form names as the Fade's plot action buttons show them (core talk table
#      338179-338182) and the passage templates each form opens.
#   N  island names (Fade map pins, talk table).
# Hand-written from the journal texts (.plo) and the GameBanshee walkthrough
# (gamebanshee.com/dragonageorigins/walkthrough/thefade-*.php, read 2026-11-25):
#   G  the goals in the order the guide offers them.
#   R  rewards: the 21 attribute essences (templates cir000ip_reward_*). The will and
#      magic ones run cir000ip_will_reward / cir000ip_magic_reward, which check the
#      spirit form (they name cir000ip_fade_spirit_fx); GameBanshee says the same for
#      the willpower essences of Weisshaupt, the Raw Fade and the Darkspawn Invasion.
#
# usage: python fadeindex.py   (paths fixed below)
import os, sys, glob, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gff3 import GFF

WORK = os.path.join(HERE, '..', 'work', 'fade')
OUT = os.path.join(HERE, '..', 'data', 'fade.txt')

AREAS = ['cir300ar_fade', 'cir310ar_fade_burning_tower', 'cir320ar_fade_darkspawn_inv',
         'cir330ar_fade_mage_asunder', 'cir340ar_fade_templar_night', 'cir350ar_fade_weisshaupt',
         'cir360ar_sloth_demon']
HAZARDS = ('cir300tr_firey_death', 'cir340tr_fire_blocker')
# Passage templates: form word ('' = none needed); in-place ones are doors, not jumps.
PASSAGES = {
    'cir000ip_fade_mouse_hole': 'mouse',
    'cir000ip_fade_spirit_portal': 'spirit',
    'cir000ip_raw_fade_jump': '',
    'cir000ip_raw_fade_barr': '',
    'cir000ip_fade_jump_door': '',
    'cir000ip_fade_portal': '',
    'cir330ip_stairs_up': '',
    'cir330ip_stairs_down': '',
}

FORMS = [  # word, name on the button, templates it opens in place (doors)
    ('mouse', 'Мышь', ''),
    ('spirit', 'Дух', ''),
    # the flame barrier of Mage Asunder and the second blocker of the Templar's Nightmare
    # (script cir000ip_fade_door: ASUNDER_FLAME_BARRIER, NIGHTMARE_GOLEM_BURNING_BLOCKER)
    ('fire', 'Огненное создание', 'cir330ip_fade_door_quest,cir000ip_fdoor_second_blocker'),
    ('golem', 'Голем', 'cir000ip_fade_golem_door'),
]
ISLANDS = [
    ('cir300ar_fade', 'Первозданная Тень'),
    ('cir310ar_fade_burning_tower', 'Горящая Башня'),
    ('cir320ar_fade_darkspawn_inv', 'Вторжение порождений тьмы'),
    ('cir330ar_fade_mage_asunder', 'Маг на той стороне'),
    ('cir340ar_fade_templar_night', 'Кошмарный сон храмовника'),
    ('cir350ar_fade_weisshaupt', 'Крепость Вейсхаупт'),
    ('cir360ar_sloth_demon', 'Святая святых'),
    # Companions' nightmares (Fade map pin names, single player talk table 318279...).
    ('cir361ar_alistair', 'Кошмарный сон Алистера'),
    ('cir362ar_dog', 'Кошмарный сон собаки'),
    ('cir363ar_leliana', 'Кошмарный сон Лелианы'),
    ('cir365ar_morrigan', 'Кошмарный сон Морриган'),
    ('cir366ar_oghren', 'Кошмарный сон Огрена'),
    ('cir368ar_sten', 'Кошмарный сон Стэна'),
    ('cir369ar_wynne', 'Кошмарный сон Винн'),
    ('cir370ar_zevran', 'Кошмарный сон Зеврана'),
]
# Goals, in order. give: done when the form is on the panel. boss: done when the quest is
# completed or its journal text holds the marker (the island's DONE flag text).
GOALS = [
    ('cir300ar_fade', 'give', 'mouse', '', 'cir300cr_mage_apprentice',
     'Найдите мышь, ученика мага: её терзает демон гнева. После боя мышь научит облику мыши, он проходит через мышиные норы.'),
    ('cir310ar_fade_burning_tower', 'give', 'fire', '', 'cir310cr_templar_dreamer',
     'Найдите спящего храмовника. Вместе с огненным демоном он нападёт; одолейте его, и он научит облику огненного создания, которое проходит сквозь пламя.'),
    ('cir320ar_fade_darkspawn_inv', 'give', 'spirit', '', 'cir320cr_templar_spirit',
     'Найдите дух храмовника, его окружили порождения тьмы. Помогите ему, и он научит облику духа, который проходит через двери для духов.'),
    ('cir330ar_fade_mage_asunder', 'give', 'golem', '', 'cir330cr_cursed_mage',
     'Найдите проклятого мага, его мучают жрицы и каменные големы. Спасите его, и он научит облику голема, который ломает тяжёлые двери.'),
    ('cir320ar_fade_darkspawn_inv', 'boss', 'cir320pt_darkspawn', 'Ты победил могучее', 'cir320cr_ogre_boss',
     'Главный враг острова: огромное порождение тьмы за тяжёлой дверью. Бейте издалека, вблизи оно сбивает с ног.'),
    ('cir310ar_fade_burning_tower', 'boss', 'cir310pt_burning_tower', 'демона гнева', 'cir310cr_rage_demon_boss',
     'Главный враг острова: демон гнева за укреплённой дверью. Против огня хорош облик огненного создания.'),
    ('cir330ar_fade_mage_asunder', 'boss', 'cir330pt_mage_asunder', 'демона голода', 'cir330cr_hunger_demon_boss',
     'Главный враг острова: демон голода в глубине кошмара.'),
    ('cir340ar_fade_templar_night', 'boss', 'cir340pt_nightmare', 'демона гордыни', 'cir340cr_succubus_boss',
     'Главный враг острова: демон гордыни. Он убегает через мышиную нору, за ним нужно следовать. Здесь пригодятся все облики.'),
    ('cir300ar_fade', 'boss', 'cir300pt_raw_fade', 'Ты победил их', 'cir300cr_desire_demon_boss',
     'Главный враг острова: демонесса желания за дверью для духов, в центре Первозданной Тени.'),
    # companion: done when the companion's quest is completed, its text holds the marker
    # (the RETURNS_TO_PARTY flag's text), or the quest is not in the journal (not in the
    # party). Each nightmare opens after the two island demons next to it (GameBanshee).
    ('cir361ar_alistair', 'companion', 'cir300pt_fade_alistair', 'Вы вызволили Алистера', 'cir300cr_goldanna',
     'Освободите Алистера из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir362ar_dog', 'companion', 'cir300pt_fade_dog', 'Вы обнаружили свою собаку', '',
     'Освободите пса из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir363ar_leliana', 'companion', 'cir300pt_fade_leliana', 'Вы освободили Лелиану', 'cir300cr_lelianas_mother',
     'Освободите Лелиану из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir365ar_morrigan', 'companion', 'cir300pt_fade_morrigan', 'Вы освободили Морриган', 'cir300cr_flemeth',
     'Освободите Морриган из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir366ar_oghren', 'companion', 'cir300pt_fade_oghren', 'Вы спасли Огрена', 'cir300cr_og_dwarf1',
     'Освободите Огрена из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir368ar_sten', 'companion', 'cir300pt_fade_sten', 'Стэн, кажется, понимал', 'cir300cr_beresaad1',
     'Освободите Стэна из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir369ar_wynne', 'companion', 'cir300pt_fade_wynne', 'Винн пленил кошмар', 'cir300cr_dead_apprentice',
     'Освободите Винн из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('cir370ar_zevran', 'companion', 'cir300pt_fade_zevran', 'Зевран вновь переживал', 'cir300cr_zev_torture_1',
     'Освободите Зеврана из кошмара: поговорите с теми, кто там, и одолейте демона. Освобождённые спутники помогут против демона праздности.'),
    ('*', 'rewards', '', '', '',
     'Перед демоном праздности соберите все эссенции: каждая навсегда добавляет единицу к характеристике, после Тени сюда не вернуться.'),
    ('cir360ar_sloth_demon', 'boss', 'cir300pt_fade', 'Демон праздности побежден', 'cir300cr_sloth_demon',
     'Демон праздности. Его придётся одолеть несколько раз, он меняет облик; освобождённые спутники помогут.'),
]


def structs(path):
    return GFF(open(path, 'rb').read()).struct(0)


def main():
    lines = ['# Fade guide index (games\\dao\\tools\\fadeindex.py, from the game files):',
             '# H area x,y ... fire wall | T area tag x y passage destination | F word name doors',
             '# N area island name | G area give|boss|rewards form|quest done-marker target-tag text',
             '# R area tag x y form (attribute essence; form it needs, empty for none)']
    for word, name, doors in FORMS:
        lines.append('F\t%s\t%s\t%s' % (word, name, doors))
    for area, name in ISLANDS:
        lines.append('N\t%s\t%s' % (area, name))
    for g in GOALS:
        lines.append('G\t' + '\t'.join(g))
    nh = nt = 0
    nr = [0]
    for area in AREAS:
        p = os.path.join(WORK, area + '.are')
        if not os.path.exists(p):
            continue
        top = structs(p)
        for t in top.get('TriggerList', []):
            if t.get('Tag') not in HAZARDS:
                continue
            x0, y0 = t['XPosition'], t['YPosition']
            pts = ['%.2f,%.2f' % (x0 + q['XPoint'], y0 + q['YPoint']) for q in t.get('Geometry', [])]
            if len(pts) >= 2:
                lines.append('H\t%s\t%s' % (area, ' '.join(pts)))
                nh += 1
        wps = {}
        for w in top.get('WaypointList', []):
            wps.setdefault(w.get('Tag'), (w['XPosition'], w['YPosition']))
        for o in top.get('PlaceableList', []):
            tpl = o.get('TemplateResRef') or ''
            if tpl.startswith('cir000ip_reward_'):
                need = 'spirit' if tpl in ('cir000ip_reward_will', 'cir000ip_reward_magic') else ''
                lines.append('R	%s	%s	%.2f	%.2f	%s' % (area, o.get('Tag'), o['XPosition'], o['YPosition'], need))
                nr[0] += 1
        seen = set()
        for o in top.get('PlaceableList', []):
            tag, tpl = o.get('Tag'), o.get('TemplateResRef')
            if tpl not in PASSAGES or tag not in wps or tag in seen:
                continue
            seen.add(tag)
            x, y = wps[tag]
            lines.append('T\t%s\t%s\t%.2f\t%.2f\t%s' % (area, tag, x, y, PASSAGES[tpl]))
            nt += 1
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    print('fade.txt: %d fire walls, %d passages, %d rewards, %d goals -> %s' % (nh, nt, nr[0], len(GOALS), os.path.normpath(OUT)))


main()
