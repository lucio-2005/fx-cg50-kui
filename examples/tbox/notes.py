# Notes, also from the other tools: a list that changes, and questions
import kui
from tbox.shared import notes

def add():
  text = kui.ask("New note:")
  if text: notes.append(text)

def change():
  if not notes: return
  i = kui.selected()
  text = kui.ask("Change it:", str, notes[i])
  if text: notes[i] = text

def delete():
  if notes and kui.confirm("Delete this?\n" + notes[kui.selected()]):
    notes.pop(kui.selected())

def open():
  # The list always shows what's in notes. EXE shows all of a long note.
  kui.pick("NOTES", notes, lambda i: kui.message(notes[i]),
    (("ADD", add), ("CHANGE", change), ("DELETE", delete)))
