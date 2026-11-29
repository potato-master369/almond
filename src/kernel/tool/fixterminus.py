import re

with open("terminus.c", "r") as f:
    data = f.read()

data = re.sub(
    r'\b0b([01]+)\b',
    lambda m: "0x{:02X}".format(int(m.group(1), 2)),
    data
)

with open("terminus.c", "w") as f:
    f.write(data)
