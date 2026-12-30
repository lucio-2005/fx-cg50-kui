# WINDOWS: small windows over the screen, which wait for an answer
# Shows: kui.message, kui.confirm, kui.ask, kui.progress
import kui

def message():
  kui.message("Lines are split when they're too long.\nOr here, with \\n.")

def confirm():
  # True for F1 (yes), False for F6 (no) and EXIT
  if kui.confirm("Do you like kui?"): kui.message("Thank you!")

def ask_text():
  # None if EXIT was pressed
  name = kui.ask("Your name?")
  if name is not None: kui.message("Hello, %s!" % name)

def ask_number():
  # The second argument is the type, and the third is the value to start with
  r = kui.ask("Resistance?", kui.number("ohm"), 4700)
  if r is not None: kui.message("Twice as much is " + kui.si(2 * r, 4, "ohm"))

def progress():
  # For slow work. EXIT stops it at the next kui.progress, and goes back to the list.
  total = 0
  for i in range(20000):
    if i % 200 == 0: kui.progress(i // 200, "Adding numbers")
    total += i
  kui.message("The sum is %d" % total)

EXAMPLES = (
  ("Message", message),
  ("Question", confirm),
  ("Ask for a text", ask_text),
  ("Ask for a number", ask_number),
  ("Progress of slow work", progress),
)
