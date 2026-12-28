# Lists, questions and progress. Copy this file and kui.mpy to the calculator,
# then open this one. Up and down: move   left and right: page   EXIT: back
import kui
import time

# --- A list that changes ---
todo = ["Buy bread", "Study circuits", "Charge the calculator"]

def add():
  text = kui.ask("What do you have to do?")
  if text: todo.append(text)

def delete():
  if todo and kui.confirm("Delete this?\n" + todo[kui.selected()]):
    todo.pop(kui.selected())

def change(i):
  text = kui.ask("Change it:", str, todo[i])
  if text: todo[i] = text

def open_todo():
  kui.pick("TO DO", todo, change, (("ADD", add), ("DELETE", delete)))

# --- A very long list, where a function makes each line when it's needed ---
def square(i): return "%d x %d = %d" % (i, i, i * i)
def open_squares():
  kui.pick("SQUARES", (100000, square), lambda i: kui.message(square(i)))

# --- Something slow, which EXIT cancels ---
def slow():
  try:
    for i in range(101):
      kui.progress(i, "Counting to 100")
      time.sleep(0.03)
    kui.message("Finished")
  except kui.Cancel:
    kui.message("Cancelled")

def guess():
  n = kui.ask("6 x 7 = ?", int)
  if n is not None: kui.message("Right!" if n == 42 else "No, it's 42")

MENU = (("To do", open_todo), ("100,000 squares", open_squares),
  ("Something slow", slow), ("A question", guess))
kui.pick("LISTS AND WINDOWS", [name for name, _ in MENU], lambda i: MENU[i][1]())
kui.run()
