# Flashcards from a text file, such as cards.txt. Each line of the file is
# "question :: answer", and a side that starts with $ is a formula.
# F1 or EXE: show, or you knew it   F2: ask it again later   EXIT: back
import kui
from gint import *
import random

def load(path):
  with open(path) as f:
    return [[s.strip() for s in l.split("::")] for l in f.read().split("\n") if "::" in l]

def side(y, text):
  if text[:1] == "$": kui.formula(198, y, text[1:], 0, 1)
  else: kui.text(198, y, text, 0, 2, 1)

def study(cards):
  def draw():
    kui.status(("Cards", "%d left" % len(cards)))
    side(50, cards[0][0])
    if fkeys != SHOW:
      kui.rect(60, 105, 335, 105, C_RGB(20, 20, 20))
      side(120, cards[0][1])
  def show(): fkeys[:] = ANSWER
  def answer(known):
    fkeys[:] = SHOW
    card = cards.pop(0)
    if not known: cards.append(card)      # ask it again later
    if not cards:
      kui.back()
      kui.message("You know all of them!")
  SHOW = [("SHOW", show)]
  ANSWER = [("YES", lambda: answer(True)), ("NO", lambda: answer(False))]
  fkeys = SHOW[:]                         # the labels can change at any time
  # EXE is the same as F1
  kui.screen(draw, lambda k: fkeys[0][1]() if k == KEY_EXE else None, fkeys)

def start():
  path = kui.choose_file("", ".txt")
  cards = load(path) if path else []
  if cards: study(sorted(cards, key=lambda c: random.random()))
  elif path: kui.message("There are no cards in this file")

kui.menu("FLASHCARDS", (("Study", C_RGB(4, 14, 28), r"\frac{?}{!}", start),))
kui.run()
