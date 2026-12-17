#Makes Pictures.hex, the pictures of the program that walks Maki (Sprites.cpp), from Graphics.sft (TestSFTLib's, the one
#Andre65's Maki programs draw) and from HCP65's Sprites/Images, which has where each walking frame's pixels are in a frame
#of 42 by 91 (MakiWalk.png: Graphics.sft's are cut to their pixels) and the flower's shape (Flower.png).
#
#Pictures.hex is two banks, at 0 and at 0x10000, each address an offset in the program's (Pictures.asm):
#  The stage: 320 by 200 bytes, a pixel each in the board's colours, with the line that says what to do written on it.
#  The sprites: SSpritesPictures (Sprites.h), then the runs and the spans it has the offsets of.
#
#A picture's runs are its pixels from left to right and from the top down.  A run is two words, how far its first pixel
#is after the last run's end (the picture's top left to begin with) on a screen of 320 pixels a row, and how many pixels
#less one, then the pixels.  A count of 0x8000 ends them.  Spans are the same without the pixels: one for each row of
#the picture, from its first pixel to its last, to draw what is behind it again.
#
#Run it from this directory, with HCP65 beside SFT65: python MakePictures.py
import struct
import zlib

GRAPHICS = '../../SFT-Emulator/TestSFTLib/TestSFTLib/Input/Graphics.sft'
HCP65_IMAGES = '../../../HCP65/Sprites/Images/'
SCREEN_WIDTH = 320
MAKI_WIDTH = 42
MAKI_HEIGHT = 91
WALK_FRAMES = 6
FLOWER_X = 277				#Where Flower.png is on the stage (its MakeFlower.py).
FLOWER_Y = 153
ROW_START = 0x8000			#Graphics.sft's run flags: the run is on the next row,
RUN_SKIP = 0x7FFF			#and how many pixels it is after the last.
END = 0x8000
WHITE = 0xFF
BLACK = 0x00
TEXT = 'SNES pad 1: Left and Right walk Maki'
TEXT_X = 8
TEXT_Y = 5
LETTERS = {					#Andre65's Font5x7.c's: seven rows, bit 4 the leftmost of five pixels.
	' ': (0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
	'1': (0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E),
	':': (0x00, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00),
	'E': (0x1F, 0x10, 0x10, 0x1C, 0x10, 0x10, 0x1F),
	'L': (0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F),
	'M': (0x11, 0x1B, 0x15, 0x11, 0x11, 0x11, 0x11),
	'N': (0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11),
	'R': (0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11),
	'S': (0x0E, 0x11, 0x10, 0x0E, 0x01, 0x11, 0x0E),
	'a': (0x00, 0x0E, 0x01, 0x0D, 0x13, 0x13, 0x0D),
	'd': (0x01, 0x01, 0x01, 0x07, 0x09, 0x09, 0x07),
	'e': (0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0F),
	'f': (0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08),
	'g': (0x0E, 0x11, 0x13, 0x0D, 0x01, 0x01, 0x0E),
	'h': (0x10, 0x10, 0x10, 0x16, 0x19, 0x11, 0x11),
	'i': (0x00, 0x04, 0x00, 0x0C, 0x04, 0x04, 0x0E),
	'k': (0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12),
	'l': (0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04),
	'n': (0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11),
	'p': (0x00, 0x1C, 0x12, 0x12, 0x1C, 0x10, 0x10),
	't': (0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06),
	'w': (0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A),
}


def ReadGraphics(path):
	"""Each of the file's pictures as rows of pixels, None where there isn't one."""
	data = open(path, 'rb').read()
	magic, count = struct.unpack_from('<HH', data, 0)
	assert magic == 0xE4EF
	at = 4
	pictures = []
	for _ in range(count):
		size, = struct.unpack_from('<H', data, at)
		start = at + 2
		kind, width, height = struct.unpack_from('<HHH', data, start)
		rows = [[None] * width for _ in range(height)]
		at = start + 6
		if not pictures:				#The stage is opaque: all its pixels.
			for y in range(height):
				rows[y] = list(data[at + y * width:at + (y + 1) * width])
		else:
			x = y = 0
			while True:
				flags, length = struct.unpack_from('<HH', data, at)
				at += 4
				if flags == 0 or length == 0:
					break
				if flags & ROW_START:
					y += 1
					x = 0
				x += flags & RUN_SKIP
				rows[y][x:x + length] = data[at:at + length]
				at += length
				x += length
		assert all(len(row) == width for row in rows)
		pictures.append(rows)
		at = start - 2 + size		#The size has itself in it.
	return pictures


def ReadShape(path):
	"""A PNG with an alpha channel, as rows of whether each pixel is there."""
	data = open(path, 'rb').read()
	width, height, depth, colours = struct.unpack('>IIBB', data[16:26])
	assert (depth, colours) == (8, 6)
	packed = b''
	at = 8
	while at < len(data):
		size, = struct.unpack('>I', data[at:at + 4])
		if data[at + 4:at + 8] == b'IDAT':
			packed += data[at + 8:at + 8 + size]
		at += 12 + size
	raw = zlib.decompress(packed)
	stride = width * 4
	before = bytes(stride)
	shape = []
	for y in range(height):
		start = y * (stride + 1)
		row = bytearray(raw[start + 1:start + 1 + stride])
		for i in range(stride):
			left = row[i - 4] if i >= 4 else 0
			up = before[i]
			corner = before[i - 4] if i >= 4 else 0
			guess = left + up - corner
			paeth = min((abs(guess - left), 0, left), (abs(guess - up), 1, up), (abs(guess - corner), 2, corner))[2]
			row[i] = (row[i] + (0, left, up, (left + up) // 2, paeth)[raw[start]]) & 0xFF
		shape.append([row[x * 4 + 3] >= 128 for x in range(width)])
		before = row
	return shape


def Place(picture, shape):
	"""How many pixels of the picture aren't shape's, and it in a frame shape's size, where that is the fewest."""
	best = None
	width = len(picture[0])
	for y in range(len(shape) - len(picture) + 1):
		for x in range(len(shape[0]) - width + 1):
			frame = [[None] * len(shape[0]) for _ in shape]
			for row in range(len(picture)):
				frame[y + row][x:x + width] = picture[row]
			wrong = sum((frame[j][i] is not None) != shape[j][i] for j in range(len(shape)) for i in range(len(shape[0])))
			if best is None or wrong < best[0]:
				best = (wrong, frame)
	return best


def Mirror(frame):
	return [row[::-1] for row in frame]


def MakeRuns(rows, pixels):
	"""The runs of rows with their pixels, or their spans without."""
	out = b''
	end = 0
	for y, row in enumerate(rows):
		there = [x for x in range(len(row)) if row[x] is not None]
		if not there:
			continue
		if pixels:
			starts = [x for x in there if x == 0 or row[x - 1] is None]
			stops = [x + 1 for x in there if x + 1 == len(row) or row[x + 1] is None]
		else:
			starts = [there[0]]
			stops = [there[-1] + 1]
		for start, stop in zip(starts, stops):
			out += struct.pack('<HH', y * SCREEN_WIDTH + start - end, stop - start - 1)
			if pixels:
				out += bytes(row[start:stop])
			end = y * SCREEN_WIDTH + stop
	return out + struct.pack('<HH', 0, END)


def WriteText(stage):
	"""White, with a black edge so that it can be read over the sky and the rocks."""
	edge = [(x, y) for x in (-1, 0, 1) for y in (-1, 0, 1)]
	for colour, offsets in ((BLACK, edge), (WHITE, [(0, 0)])):
		for i, letter in enumerate(TEXT):
			for row in range(7):
				for column in range(5):
					if LETTERS[letter][row] & (0x10 >> column):
						for x, y in offsets:
							stage[TEXT_Y + row + y][TEXT_X + i * 6 + column + x] = colour


def WriteHex(path, banks):
	def Record(kind, address, data):
		record = struct.pack('>BHB', len(data), address, kind) + data
		return ':' + record.hex().upper() + '%02X\n' % (-sum(record) & 0xFF)

	with open(path, 'w', newline='\n') as file:
		for bank, data in enumerate(banks):
			assert len(data) <= 0x10000
			file.write(Record(4, 0, struct.pack('>H', bank)))
			for at in range(0, len(data), 32):
				file.write(Record(0, at, data[at:at + 32]))
		file.write(Record(1, 0, b''))


pictures = ReadGraphics(GRAPHICS)
stage = pictures[0]
assert (len(stage), len(stage[0])) == (200, SCREEN_WIDTH)
assert (len(pictures[1]), len(pictures[1][0])) == (MAKI_HEIGHT, MAKI_WIDTH)

right = [pictures[1]]
walk = ReadShape(HCP65_IMAGES + 'MakiWalk.png')
for i in range(WALK_FRAMES):
	wrong, frame = Place(pictures[2 + i], [row[i * MAKI_WIDTH:(i + 1) * MAKI_WIDTH] for row in walk])
	print('Walking frame %d: %d pixels not as MakiWalk.png has them' % (i, wrong))
	right.append(frame)
frames = right + [Mirror(frame) for frame in right]

shape = ReadShape(HCP65_IMAGES + 'Flower.png')
flower = [[stage[FLOWER_Y + y][FLOWER_X + x] if shape[y][x] else None for x in range(len(shape[0]))] for y in range(len(shape))]
WriteText(stage)

#SSpritesPictures, then what it has the offsets of.
parts = [MakeRuns(flower, True)]
for frame in frames:
	parts += [MakeRuns(frame, True), MakeRuns(frame, False)]
offsets = []
at = len(parts) * 2
for part in parts:
	offsets.append(at)
	at += len(part)
sprites = struct.pack('<%dH' % len(offsets), *offsets) + b''.join(parts)
WriteHex('Pictures.hex', [bytes(pixel for row in stage for pixel in row), sprites])
print('The flower is %d by %d; the sprites are %d bytes' % (len(flower[0]), len(flower), len(sprites)))
