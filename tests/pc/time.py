# The clock of kui_pc.py, instead of the computer's
import kui_pc
def monotonic(): return kui_pc.clock / 1000
def sleep(s): kui_pc.clock += int(s * 1000)
