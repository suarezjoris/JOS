# JOS Assembly Language Test
# Prints the alphabet A-Z!

SET A 65
:L
PRC A
ADD A 1
JLT A 91 :L
PRC 13
PRC 10
HLT
