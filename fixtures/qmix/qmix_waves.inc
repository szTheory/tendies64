# Authored waveform data and volume tables of the Phase 14 mixer guest (fixtures/qmix/qmix.S).
# Every value here is authored by this repository; none is copied from any upstream file.
# The model (fixtures/qmix/qmix_model.py) parses this file: labels, ".balign 8", ".hword" and
# ".byte" lists, and one ".ifdef QMIX_WRONG_SAMPLE / .else / .endif" block.
#
# Set design rules (docs/spec/audio-mixer-cases.md): every channel with a nonzero right volume has
# a non-negative sample at indices 7, 15, 23, 30, 31, 38, 39, 47, 55, 63, 71 and 79 (the last frame
# of every 8-frame group and of every call of the five commands); channel 1 is hard panned left;
# channel 8 is the silent ninth channel (volume 0 on both sides). Samples 0 to 5 of channels 0 to 2
# and samples 4 and 5 of channels 3 to 7 carry the hand anchor rows.

        .balign 8
# 32 left volumes then 32 right volumes (unsigned halfwords), shared by every settings block.
mx_volumes_l:
        .hword 0x6000, 0x6000, 0xFFFC, 0x4000, 0x2000, 0x4567, 0x4800, 0x3000
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0
mx_volumes_r:
        .hword 0x8000, 0x0000, 0x4000, 0x2000, 0x6000, 0x1235, 0x1800, 0x5000
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0

# Effective volumes (volume * global volume 0x8000) >> 16 of the table above: the values the guest
# patches into the filter-state region of its overlay data copy (the filter fixed point).
mx_xvol_l:
        .hword 0x3000, 0x3000, 0x7FFE, 0x2000, 0x1000, 0x22B3, 0x2400, 0x1800
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0
mx_xvol_r:
        .hword 0x4000, 0x0000, 0x2000, 0x1000, 0x3000, 0x091A, 0x0C00, 0x2800
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0
        .hword 0, 0, 0, 0, 0, 0, 0, 0

# Channel 0: 16-bit, 80 samples (QMIX-A1, A2, A3). Sample 10 is the one the wrong-sample control changes.
        .balign 8
mx_wave0:
        .hword 8192, 3, -3, 32767, 0, 0, -3047, 18243
.ifdef QMIX_WRONG_SAMPLE
        .hword 8331, 21251, -4660, 22627, 20031, 4113, 22204, 17124
.else
        .hword 8331, 21251, 4660, 22627, 20031, 4113, 22204, 17124
.endif
        .hword 29248, -12774, 14223, 8811, 25344, 1050, 28418, 9310
        .hword 3283, -26458, 25520, -18748, -22617, 287, 19981, 7731
        .hword -22276, -14720, 105, 21388, 24635, 14943, 16921, 15083
        .hword -603, -16450, -28940, -28936, 22798, -19785, 21657, 23740
        .hword 11212, -21123, -24092, 259, 16427, 20506, -14777, 14062
        .hword 9707, -3257, 19573, -772, -19889, -15810, 19421, 24181
        .hword 18341, -17679, 12206, 26769, 19216, 27505, -29757, 23494
        .hword -15142, 22773, -1895, 7594, 28539, -27802, 23802, 23491

# Channel 1: 8-bit, 80 samples (QMIX-A2, A3), hard panned left.
        .balign 8
mx_wave1:
        .byte  0x10, 0xF0, 0x01, 0x7F, 0x40, 0xC0, 0x52, 0xCD
        .byte  0x11, 0x37, 0x27, 0x2B, 0xAB, 0xA9, 0x41, 0x4F
        .byte  0xF8, 0xB6, 0x2B, 0xD4, 0x63, 0x5B, 0x33, 0x17
        .byte  0x19, 0x54, 0x63, 0x35, 0x06, 0x1C, 0x87, 0x07
        .byte  0xD6, 0xF0, 0x2D, 0x2C, 0xF4, 0xCC, 0x9F, 0xFE
        .byte  0x8D, 0x6C, 0xEA, 0x9B, 0x8D, 0x4C, 0xDA, 0xDC
        .byte  0xA0, 0xA7, 0xFB, 0x60, 0x32, 0x7A, 0x98, 0x81
        .byte  0x6E, 0x80, 0xBE, 0x5C, 0x41, 0x37, 0x39, 0xCD
        .byte  0x56, 0xD9, 0x94, 0x70, 0x1B, 0x63, 0x1D, 0xA0
        .byte  0xBA, 0x91, 0xDE, 0x7A, 0x20, 0xDE, 0xA4, 0xDA

# Channel 2: 16-bit, 80 samples (QMIX-A2, A3); left effective volume 0x7FFE (the wrap row).
        .balign 8
mx_wave2:
        .hword -22958, 29844, -681, 32767, 0, 0, -13719, 7644
        .hword -1690, 19989, -5049, -13414, -11338, 9944, 9221, 5499
        .hword -15067, 10781, -28144, -3083, -2550, 68, 11476, 27876
        .hword 11348, 29922, -12086, 7051, 23848, -3351, 6534, 12926
        .hword -13650, 11693, -21286, 15588, 25152, 20191, 15305, 18091
        .hword 21258, -20017, -15876, -307, 26337, 29732, -25644, 20915
        .hword 4481, -7167, -17129, -21490, -15606, 6538, -13960, 6999
        .hword -25092, 7621, -7190, 4214, 3754, 23121, 3487, 11890
        .hword 24762, 17687, -10889, -23228, 25842, -20999, 23610, 6182
        .hword 13531, -5725, -13321, -2116, 21984, 21077, 3451, 25000

# Channel 3: 16-bit, 40 samples (QMIX-A3).
        .balign 8
mx_wave3:
        .hword 25236, 12164, -4170, -28313, 0, 0, 7606, 28940
        .hword 4526, 2958, -12413, -1484, -6809, -26590, 18980, 22325
        .hword 11421, -28649, -2354, -7636, -13085, 27510, 17562, 22308
        .hword -10522, -13378, -27783, -21753, -26251, 82, 12057, 10362
        .hword 5045, 7177, -25858, -22045, -26186, 10343, 12904, 13587

# Channel 4: 8-bit, 40 samples (QMIX-A3).
        .balign 8
mx_wave4:
        .byte  0x4B, 0x84, 0x8B, 0x5A, 0x00, 0x00, 0xA9, 0x32
        .byte  0x3A, 0x6B, 0xD8, 0xAB, 0x89, 0x24, 0x63, 0x23
        .byte  0x64, 0x71, 0x57, 0xB4, 0xB4, 0xCD, 0x80, 0x3B
        .byte  0x28, 0x76, 0x69, 0x53, 0x2B, 0x66, 0x60, 0x5A
        .byte  0xE8, 0x59, 0x6F, 0x6A, 0x4C, 0xCD, 0x62, 0x60

# Channel 5: 16-bit, 40 samples (QMIX-A3).
        .balign 8
mx_wave5:
        .hword 26791, -22280, -304, 23137, 0, 0, 14197, 8736
        .hword 29824, -15226, 5795, 28008, -28408, 6327, -24076, 22854
        .hword 9272, -16258, -12832, -3908, 16253, 17465, 2140, 18111
        .hword -23661, -14424, 17509, 3466, -8425, 15299, 9427, 8217
        .hword 19936, -24390, 5709, -10288, 7677, 6501, 7470, 6238

# Channel 6: 8-bit, 40 samples (QMIX-A3).
        .balign 8
mx_wave6:
        .byte  0xFC, 0xFB, 0x7E, 0xB4, 0x00, 0x00, 0x52, 0x76
        .byte  0x19, 0x77, 0xA8, 0x8B, 0x67, 0xC3, 0xCA, 0x4D
        .byte  0x30, 0xD3, 0xC5, 0xDA, 0x60, 0x23, 0x65, 0x0B
        .byte  0xA3, 0xEE, 0x36, 0x7F, 0x65, 0x31, 0x03, 0x10
        .byte  0xD1, 0xA7, 0x59, 0x5B, 0xD4, 0xCE, 0x04, 0x3C

# Channel 7: 16-bit, 40 samples (QMIX-A3).
        .balign 8
mx_wave7:
        .hword -18711, -27625, 12214, 1468, 0, 0, 7676, 12785
        .hword -1941, 1170, -2483, 17533, -20673, 11901, 28694, 29129
        .hword 24296, -29037, -1367, -519, -13597, -17722, -1278, 27132
        .hword -24966, 9075, 1303, 9408, 4127, -29985, 29328, 17771
        .hword 20630, -17174, 5390, 2366, -7961, 15656, 29792, 1341

# Channel 8: 16-bit, 40 samples (QMIX-A3), the silent ninth channel: present, volume 0 on both sides.
        .balign 8
mx_wave8:
        .hword -32767, 32767, -26034, 3184, -1768, -12543, -22683, -19522
        .hword -4244, 9242, -381, 23933, 83, 29058, 25807, -19514
        .hword 29349, -8251, -6645, 24349, 17514, 16412, -15310, 2425
        .hword 10994, -5910, 22250, -20071, 16607, -3197, -2495, -1550
        .hword -4257, -16151, -10288, 2176, -6506, -2863, -24226, 5444
