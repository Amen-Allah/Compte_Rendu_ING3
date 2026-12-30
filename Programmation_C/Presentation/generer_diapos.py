# -*- coding: utf-8 -*-
"""Genere les 3 diapositives de presentation du projet (python-pptx)."""
import os
import sys
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE, MSO_CONNECTOR
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.chart.data import CategoryChartData
from pptx.enum.chart import XL_CHART_TYPE, XL_LABEL_POSITION
from pptx.oxml.ns import qn
from lxml import etree

# Par defaut, le .pptx est ecrit a cote de ce script (dossier presentation\)
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "presentation_projet.pptx")

# Palette "terminal" : ardoise profonde + vert menthe, ambre pour l'etat bloque
DARK = RGBColor(0x0F, 0x1B, 0x2D)
PANEL = RGBColor(0x1B, 0x2A, 0x41)
MINT = RGBColor(0x2D, 0xD4, 0xA7)
MINT_DARK = RGBColor(0x0E, 0x8C, 0x6E)
AMBER = RGBColor(0xF5, 0xA5, 0x24)
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
INK = RGBColor(0x1B, 0x24, 0x33)
MUTED = RGBColor(0x5B, 0x66, 0x76)
SOFT = RGBColor(0xC9, 0xD3, 0xE0)
TINT = RGBColor(0xEE, 0xF3, 0xF7)
GREY_BAR = RGBColor(0xA9, 0xB4, 0xC2)

HEAD = "Cambria"
BODY = "Calibri"
CODE = "Courier New"

prs = Presentation()
prs.slide_width = Inches(13.333)
prs.slide_height = Inches(7.5)
BLANK = prs.slide_layouts[6]


def background(slide, color):
    fill = slide.background.fill
    fill.solid()
    fill.fore_color.rgb = color


def box(slide, x, y, w, h, color, shape=MSO_SHAPE.RECTANGLE, line=None, radius=None, name=None):
    s = slide.shapes.add_shape(shape, Inches(x), Inches(y), Inches(w), Inches(h))
    if color is None:
        s.fill.background()
    else:
        s.fill.solid()
        s.fill.fore_color.rgb = color
    if line is None:
        s.line.fill.background()
    else:
        s.line.color.rgb = line[0]
        s.line.width = Pt(line[1])
        if len(line) > 2:
            s.line.dash_style = line[2]
    if radius is not None:
        s.adjustments[0] = radius
    s.shadow.inherit = False
    if name:
        s.name = name
    return s


def text(slide, x, y, w, h, runs, size=16, color=INK, font=BODY, bold=False,
         align=PP_ALIGN.LEFT, anchor=MSO_ANCHOR.TOP, margin=0, spacing=None, name=None):
    """runs : str, ou liste de paragraphes ; un paragraphe = str ou liste de (texte, options)."""
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    if name:
        tb.name = name
    tf = tb.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    for side in ("margin_left", "margin_right", "margin_top", "margin_bottom"):
        setattr(tf, side, Inches(margin))
    paras = runs if isinstance(runs, list) else [runs]
    for i, para in enumerate(paras):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.alignment = align
        if spacing is not None:
            p.space_after = Pt(spacing)
        segs = para if isinstance(para, list) else [(para, {})]
        for seg, opt in segs:
            r = p.add_run()
            r.text = seg
            f = r.font
            f.name = opt.get("font", font)
            f.size = Pt(opt.get("size", size))
            f.bold = opt.get("bold", bold)
            f.color.rgb = opt.get("color", color)
    return tb


def bullets(slide, x, y, w, h, items, size=14, color=INK, bullet_color=MINT, spacing=6):
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    for side in ("margin_left", "margin_right", "margin_top", "margin_bottom"):
        setattr(tf, side, 0)
    for i, item in enumerate(items):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(spacing)
        pPr = p._p.get_or_add_pPr()
        pPr.set("marL", str(Inches(0.22)))
        pPr.set("indent", str(-Inches(0.22)))
        buClr = etree.SubElement(pPr, qn("a:buClr"))
        clr = etree.SubElement(buClr, qn("a:srgbClr"))
        clr.set("val", str(bullet_color))
        buFont = etree.SubElement(pPr, qn("a:buFont"))
        buFont.set("typeface", "Arial")
        buChar = etree.SubElement(pPr, qn("a:buChar"))
        buChar.set("char", "\u25AA")
        r = p.add_run()
        r.text = item
        r.font.name = BODY
        r.font.size = Pt(size)
        r.font.color.rgb = color
    return tb


def number_badge(slide, x, y, n, d=0.5, fill=MINT, fg=DARK):
    c = box(slide, x, y, d, d, fill, shape=MSO_SHAPE.OVAL)
    tf = c.text_frame
    for side in ("margin_left", "margin_right", "margin_top", "margin_bottom"):
        setattr(tf, side, 0)
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.CENTER
    r = p.add_run()
    r.text = str(n)
    r.font.name = HEAD
    r.font.bold = True
    r.font.size = Pt(18)
    r.font.color.rgb = fg
    return c


def arrow(slide, x1, y1, x2, y2, color=INK, width=1.75):
    con = slide.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, Inches(x1), Inches(y1),
                                     Inches(x2), Inches(y2))
    con.line.color.rgb = color
    con.line.width = Pt(width)
    ln = con.line._get_or_add_ln()
    tail = etree.SubElement(ln, qn("a:tailEnd"))
    tail.set("type", "triangle")
    tail.set("w", "med")
    tail.set("len", "med")
    return con


def cell_text(shape, lines, size=14, color=INK, font=BODY):
    tf = shape.text_frame
    for side in ("margin_left", "margin_right", "margin_top", "margin_bottom"):
        setattr(tf, side, Inches(0.03))
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    tf.word_wrap = True
    for i, (t, opt) in enumerate(lines):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.alignment = PP_ALIGN.CENTER
        r = p.add_run()
        r.text = t
        r.font.name = opt.get("font", font)
        r.font.size = Pt(opt.get("size", size))
        r.font.bold = opt.get("bold", False)
        r.font.color.rgb = opt.get("color", color)


def slide_title(slide, title, color=INK):
    text(slide, 0.6, 0.45, 12.13, 0.75, title, size=36, color=color, font=HEAD, bold=True,
         anchor=MSO_ANCHOR.MIDDLE, name="Titre")


# ====================================================================
# Diapo 1 : theme et traitements
# ====================================================================
s1 = prs.slides.add_slide(BLANK)
background(s1, DARK)
text(s1, 0.6, 0.45, 12.13, 0.35, "PROJET PROGRAMMATION C  \u00B7  TH\u00C8ME 3", size=13,
     color=MINT, bold=True)
text(s1, 0.6, 0.85, 12.13, 0.8, "Gestion de processus et de m\u00E9moire",
     size=40, color=WHITE, font=HEAD, bold=True, anchor=MSO_ANCHOR.MIDDLE, name="Titre")
text(s1, 0.6, 1.72, 12.13, 0.4,
     "Simulateur en C (.exe) : file d'attente, allocation des ressources et ordonnancement",
     size=18, color=SOFT)
text(s1, 0.6, 2.2, 12.13, 0.35,
     [[("Bin\u00F4me : ", {"bold": True, "color": WHITE}),
       ("\u2026\u2026\u2026\u2026\u2026\u2026\u2026  &  \u2026\u2026\u2026\u2026\u2026\u2026\u2026", {"color": SOFT})]],
     size=15)

cards = [
    ("File d'attente", ["Liste cha\u00EEn\u00E9e FIFO", "Ajout et retrait", "Suppression, modification",
                        "Recherche PID / nom / priorit\u00E9", "Affichage et tri (6 crit\u00E8res)"]),
    ("M\u00E9moire", ["Blocs en tableau dynamique", "First / Best / Worst-Fit",
                                 "Processus bloqu\u00E9 puis d\u00E9bloqu\u00E9 automatiquement",
                                 "Fragmentation interne"]),
    ("Ordonnancement", ["FCFS, SJF, Round Robin", "Priorit\u00E9 non pr\u00E9emptive et pr\u00E9emptive",
                        "Diagramme de Gantt", "Attente moyenne par priorit\u00E9",
                        "Comparaison des algorithmes"]),
    ("Persistance", ["Sauvegarde et chargement (.txt)", "Rechargement au d\u00E9marrage",
                     "Journal horodat\u00E9 des op\u00E9rations", "Lignes corrompues ignor\u00E9es"]),
]
gap = 0.3
cw = (12.133 - 3 * gap) / 4
for i, (head, items) in enumerate(cards):
    x = 0.6 + i * (cw + gap)
    box(s1, x, 2.95, cw, 3.95, PANEL, shape=MSO_SHAPE.ROUNDED_RECTANGLE, radius=0.06,
        name=f"Carte {i + 1}")
    number_badge(s1, x + 0.3, 3.2, i + 1)
    text(s1, x + 0.3, 3.85, cw - 0.4, 0.45, head, size=19, color=WHITE, font=HEAD, bold=True)
    bullets(s1, x + 0.3, 4.4, cw - 0.55, 2.4, items, size=14, color=SOFT)

s1.notes_slide.notes_text_frame.text = (
    "Pr\u00E9senter le th\u00E8me 3 : on simule ce que fait un syst\u00E8me d'exploitation avec ses processus. "
    "Un processus ajout\u00E9 entre dans la file d'attente et demande un bloc m\u00E9moire ; s'il n'y en a pas, "
    "il est bloqu\u00E9. Le retrait ex\u00E9cute le premier processus pr\u00EAt et lib\u00E8re sa m\u00E9moire. "
    "Le module d'ordonnancement calcule le temps d'attente moyen selon l'algorithme et la priorit\u00E9.")

# ====================================================================
# Diapo 2 : structures de donnees
# ====================================================================
s2 = prs.slides.add_slide(BLANK)
background(s2, WHITE)
slide_title(s2, "Structures de donn\u00E9es utilis\u00E9es")

# --- Liste chainee
text(s2, 0.6, 1.45, 6.4, 0.4, "Liste cha\u00EEn\u00E9e : la file d'attente FIFO", size=20,
     font=HEAD, bold=True)
nodes = [("P1", "PRET"), ("P3", "PRET"), ("P5", "BLOQU\u00C9")]
nx, ny, nw, nh, ngap = 0.6, 2.35, 1.3, 0.8, 0.45
for i, (pid, etat) in enumerate(nodes):
    x = nx + i * (nw + ngap)
    fill = AMBER if etat.startswith("BLOQ") else MINT
    b = box(s2, x, ny, nw, nh, fill, shape=MSO_SHAPE.ROUNDED_RECTANGLE, radius=0.12,
            name=f"Noeud {pid}")
    cell_text(b, [(pid, {"bold": True, "size": 16, "color": DARK}),
                  (etat, {"size": 11, "color": DARK})])
    arrow(s2, x + nw, ny + nh / 2, x + nw + ngap, ny + nh / 2)
null_x = nx + 3 * (nw + ngap)
nb = box(s2, null_x, ny + 0.15, 0.85, 0.5, TINT, shape=MSO_SHAPE.ROUNDED_RECTANGLE, radius=0.2)
cell_text(nb, [("NULL", {"font": CODE, "size": 13, "bold": True, "color": MUTED})])
# pointeurs tete / queue
text(s2, nx, 1.92, nw, 0.3, "tete", size=13, font=CODE, bold=True, color=MINT_DARK,
     align=PP_ALIGN.CENTER)
last_x = nx + 2 * (nw + ngap)
text(s2, last_x, 1.92, nw, 0.3, "queue", size=13, font=CODE, bold=True, color=MINT_DARK,
     align=PP_ALIGN.CENTER)
text(s2, 0.6, 3.3, 6.4, 0.55,
     "Ajout en queue et retrait en t\u00EAte en O(1). Le tri par insertion r\u00E9organise directement les maillons.",
     size=13, color=MUTED)

# --- Tableau dynamique
text(s2, 0.6, 4.05, 6.4, 0.4, "Tableau dynamique : les blocs m\u00E9moire", size=20,
     font=HEAD, bold=True)
blocks = [("B1", "P5"), ("B2", "P1"), ("B3", "P3"), ("B4", "libre"), ("B5", "P2"),
          (None, None), (None, None), (None, None)]
bw, bgap, by, bh = 0.74, 0.06, 4.62, 0.8
for i, (bid, occ) in enumerate(blocks):
    x = 0.6 + i * (bw + bgap)
    if bid is None:
        from pptx.enum.dml import MSO_LINE_DASH_STYLE
        b = box(s2, x, by, bw, bh, None, line=(GREY_BAR, 1.25, MSO_LINE_DASH_STYLE.DASH))
        cell_text(b, [("\u2026", {"size": 14, "color": GREY_BAR})])
    elif occ == "libre":
        b = box(s2, x, by, bw, bh, WHITE, line=(MINT_DARK, 1.5))
        cell_text(b, [(bid, {"bold": True, "size": 14, "color": INK}),
                      (occ, {"size": 11, "color": MUTED})])
    else:
        b = box(s2, x, by, bw, bh, DARK)
        cell_text(b, [(bid, {"bold": True, "size": 14, "color": WHITE}),
                      (occ, {"size": 11, "color": MINT})])
text(s2, 0.6, by + bh + 0.08, 6.4, 0.3,
     "nb = 5          capacite = 8", size=12, font=CODE, color=MUTED)
text(s2, 0.6, 5.85, 6.4, 0.55,
     "realloc() double la capacit\u00E9 quand le tableau est plein.",
     size=13, color=MUTED)
tint = box(s2, 0.6, 6.45, 6.4, 0.6, TINT, shape=MSO_SHAPE.ROUNDED_RECTANGLE, radius=0.15)
text(s2, 0.8, 6.45, 6.0, 0.6,
     [[("Aussi : ", {"bold": True}),
       ("Simulation (r\u00E9sultats + tranches du Gantt en tableaux dynamiques), Systeme (file + historique + m\u00E9moire)", {})]],
     size=12, anchor=MSO_ANCHOR.MIDDLE)

# --- Code des structures
code_x, code_y, code_w, code_h = 7.45, 1.45, 5.28, 5.6
box(s2, code_x, code_y, code_w, code_h, DARK, shape=MSO_SHAPE.ROUNDED_RECTANGLE, radius=0.04,
    name="Code des structures")
code = """typedef struct {
    int  pid, priorite;
    char nom[21];
    int  arrivee, duree;
    int  memoire, bloc_id;
    EtatProcessus etat;
} Processus;

typedef struct Noeud {
    Processus proc;
    struct Noeud *suivant;
} Noeud;

typedef struct {
    Noeud *tete, *queue;
    int taille;
} FileAttente;

typedef struct {
    int id, taille, pid, utilise;
} Bloc;

typedef struct {
    Bloc *blocs;
    int nb, capacite;
} Memoire;"""
paras = []
for line in code.split("\n"):
    if line.startswith("}"):
        paras.append([(line, {"color": MINT, "bold": True})])
    elif line.startswith("typedef"):
        paras.append([(line, {"color": AMBER})])
    else:
        paras.append([(line if line else " ", {"color": SOFT})])
text(s2, code_x + 0.35, code_y + 0.25, code_w - 0.5, code_h - 0.4, paras, size=12, font=CODE)

s2.notes_slide.notes_text_frame.text = (
    "Deux structures du cours : la liste cha\u00EEn\u00E9e pour la file (pointeurs t\u00EAte et queue, ajout et "
    "retrait en temps constant) et le tableau dynamique pour la m\u00E9moire (malloc puis realloc qui double "
    "la capacit\u00E9). Chaque processus garde l'identifiant de son bloc ; un bloc garde le PID de son occupant.")

# ====================================================================
# Diapo 3 : organisation, robustesse, resultats
# ====================================================================
s3 = prs.slides.add_slide(BLANK)
background(s3, WHITE)
slide_title(s3, "Organisation, robustesse et r\u00E9sultats")

modules = [("main.c", "menus"), ("saisie", "entr\u00E9es s\u00FBres"), ("processus", "liste cha\u00EEn\u00E9e"),
           ("memoire", "tableau dyn."), ("systeme", "file \u2194 m\u00E9moire"),
           ("ordonnancement", "5 algorithmes"), ("fichier", "sauvegarde")]
mgap = 0.18
mw = (12.133 - 6 * mgap) / 7
for i, (mod, role) in enumerate(modules):
    x = 0.6 + i * (mw + mgap)
    fill = DARK if i == 0 else TINT
    b = box(s3, x, 1.45, mw, 0.95, fill, shape=MSO_SHAPE.ROUNDED_RECTANGLE, radius=0.15,
            name=f"Module {mod}")
    cell_text(b, [(mod, {"font": CODE, "bold": True, "size": 12,
                         "color": MINT if i == 0 else INK}),
                  (role, {"size": 12, "color": SOFT if i == 0 else MUTED})])

# --- Graphique
text(s3, 0.6, 2.75, 6.3, 0.4, "Temps d'attente moyen (jeu d'exemple, 7 processus)", size=18,
     font=HEAD, bold=True)
cd = CategoryChartData()
cd.categories = ["FCFS", "SJF", "Priorit\u00E9 non pr\u00E9emptive", "Priorit\u00E9 pr\u00E9emptive",
                 "Round Robin (q = 2)"]
cd.add_series("Attente moyenne", (15.14, 10.43, 14.00, 13.86, 18.43))
gf = s3.shapes.add_chart(XL_CHART_TYPE.BAR_CLUSTERED, Inches(0.6), Inches(3.2), Inches(6.3),
                         Inches(3.85), cd)
gf.name = "Graphique attente moyenne"
ch = gf.chart
ch.has_legend = False
ch.has_title = False
ch.font.name = BODY
ch.font.size = Pt(12)
ch.font.color.rgb = INK
plot = ch.plots[0]
plot.gap_width = 55
plot.has_data_labels = True
dl = plot.data_labels
dl.number_format = "0.00"
dl.number_format_is_linked = False
dl.position = XL_LABEL_POSITION.OUTSIDE_END
dl.font.size = Pt(12)
dl.font.color.rgb = INK
ser = plot.series[0]
for idx in range(5):
    pt = ser.points[idx]
    pt.format.fill.solid()
    pt.format.fill.fore_color.rgb = MINT_DARK if idx == 1 else GREY_BAR
cat = ch.category_axis
cat.reverse_order = True
cat.format.line.color.rgb = SOFT
cat.tick_labels.font.size = Pt(12)
cat.tick_labels.font.color.rgb = INK
val = ch.value_axis
val.visible = False
val.has_major_gridlines = False
val.maximum_scale = 22
val.minimum_scale = 0

# --- Robustesse
rows = [
    ("Saisies contr\u00F4l\u00E9es", "fgets + strtol, bornes v\u00E9rifi\u00E9es, texte vide refus\u00E9, confirmation o/n"),
    ("Erreurs g\u00E9r\u00E9es", "file vide, PID inconnu, bloc occup\u00E9, \u00E9chec de malloc / realloc"),
    ("Donn\u00E9es fiables", "rechargement au d\u00E9marrage, lignes corrompues ignor\u00E9es, coh\u00E9rence file / m\u00E9moire v\u00E9rifi\u00E9e"),
]
rx = 7.45
for i, (head, desc) in enumerate(rows):
    y = 2.85 + i * 1.42
    number_badge(s3, rx, y + 0.05, i + 1, fill=DARK, fg=MINT)
    text(s3, rx + 0.75, y, 4.53, 0.4, head, size=18, font=HEAD, bold=True)
    text(s3, rx + 0.75, y + 0.42, 4.53, 0.8, desc, size=14, color=MUTED)

s3.notes_slide.notes_text_frame.text = (
    "Le main ne contient que les menus ; chaque traitement est dans son module .c avec son .h. "
    "Sur le jeu d'exemple, SJF donne la plus petite attente moyenne ; les algorithmes \u00E0 priorit\u00E9 "
    "favorisent les processus de priorit\u00E9 1 au d\u00E9triment des autres (risque de famine). "
    "Encha\u00EEner ensuite sur la d\u00E9monstration en direct.")

prs.save(OUT)
print("ok", OUT)
