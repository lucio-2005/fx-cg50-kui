# Counts the errors that kui shows in a message, as each one uses a StringIO
import uio, kui_pc
open = uio.open
def StringIO():
  kui_pc.errors += 1
  return uio.StringIO()
