"""Authored RSP decode table for the UCODE-03 corpus scan (plan 13-06).

Transcribed from docs/spec/rsp-instructions.md (the instruction ledger, which in
turn follows the pinned RSP Programmer's Guide) and from the primary encoding
layout of the MIPS-derived RSP: primary opcode in bits 31..26, rs 25..21, rt
20..16, rd 15..11, shamt 10..6, function 5..0; for the vector formats the
element field is bits 24..21 (vector arithmetic) or bits 10..7 (vector memory
and scalar moves), the vector memory subopcode is bits 15..11.

Independence is weak and is stated plainly: the author of this table had read the
emulation core before writing it, so agreement with the core probe is a check of
transcription, not an independent proof. Mnemonic and field names come from the
specification ledger, which owns them. Where the specification is silent the
table says "unspecified" (status UNSPECIFIED) and the agreement step must carry a
written row for the word; the scan reports how many corpus words hit such a
form (expected: none).

Every encoding below is a field tuple (opcode, sub-opcode, element or
destination number). No whole instruction word and no word mask is written in
this file, so no corpus word can appear in it.

classify(word, rdp_profile=True, family=True) returns a Verdict. family=True is
the probe target, the v1.3 family (descriptor 14, model 22, state 27), which adds
the rows of docs/spec/rsp-family-decode-cases.md (plan 15-06): VMOV, VRCP, VRCPL
and VRCPH accept a destination element field of 8 to 15, and LDV accepts element
4; and row V1 of docs/spec/rsp-family-accumulator-cases.md (plan 15-07): VSAR
accepts raw elements 8, 9 and 10. family=False is the guide-transcribed table of every earlier id. The statuses
are:
  ACCEPTED     the specification lists the form as implemented
  REFUSED      the specification lists the form as refused or reserved
  UNSPECIFIED  the specification is silent about the field combination
"""

from collections import namedtuple

ACCEPTED = "accepted"
REFUSED = "refused"
UNSPECIFIED = "unspecified"
UNCLASSIFIED = "unclassified"

# status, mnemonic, field (empty when the whole form is refused or accepted), why
Verdict = namedtuple("Verdict", "status mnemonic field why")

# SPECIAL (opcode 0): function -> (mnemonic, kind). The kind names which reserved
# fields the specification requires to be zero.
_SPECIAL = {
    0: ("SLL", "shift"), 2: ("SRL", "shift"), 3: ("SRA", "shift"),
    4: ("SLLV", "varshift"), 6: ("SRLV", "varshift"), 7: ("SRAV", "varshift"),
    8: ("JR", "jr"), 9: ("JALR", "jalr"), 13: ("BREAK", "any"),
    32: ("ADD", "alu"), 33: ("ADDU", "alu"), 34: ("SUB", "alu"),
    35: ("SUBU", "alu"), 36: ("AND", "alu"), 37: ("OR", "alu"),
    38: ("XOR", "alu"), 39: ("NOR", "alu"), 42: ("SLT", "alu"),
    43: ("SLTU", "alu"),
}

_REGIMM = {0: "BLTZ", 1: "BGEZ", 16: "BLTZAL", 17: "BGEZAL"}

# primary opcode -> mnemonic for the opcodes without a sub-format
_PRIMARY = {
    2: "J", 3: "JAL", 4: "BEQ", 5: "BNE", 6: "BLEZ", 7: "BGTZ",
    8: "ADDI", 9: "ADDIU", 10: "SLTI", 11: "SLTIU", 12: "ANDI", 13: "ORI",
    14: "XORI", 15: "LUI",
    32: "LB", 33: "LH", 35: "LW", 36: "LBU", 37: "LHU",
    40: "SB", 41: "SH", 43: "SW",
}

# vector memory subopcode -> (load mnemonic, store mnemonic, element rule)
# element rules: any, even, mul4, zero_or_eight, zero, free (specification silent)
_VMEM = {
    0: ("LBV", "SBV", "any"),
    1: ("LSV", "SSV", "even"),
    2: ("LLV", "SLV", "mul4"),
    3: ("LDV", "SDV", "zero_or_eight"),
    4: ("LQV", "SQV", "zero"),
    5: ("LRV", "SRV", "zero"),
    6: ("LPV", "SPV", "free"),
    7: ("LUV", "SUV", "free"),
    8: ("LHV", "SHV", "free"),
    9: ("LFV", "SFV", "zero_or_eight"),
    10: (None, "SWV", "even"),
    11: ("LTV", "STV", "even"),
}

# COP2 vector function -> mnemonic (the implemented slots of the ledger table)
_VFUNC = {
    0x00: "VMULF", 0x01: "VMULU", 0x02: "VRNDP", 0x03: "VMULQ",
    0x04: "VMUDL", 0x05: "VMUDM", 0x06: "VMUDN", 0x07: "VMUDH",
    0x08: "VMACF", 0x09: "VMACU", 0x0A: "VRNDN", 0x0B: "VMACQ",
    0x0C: "VMADL", 0x0D: "VMADM", 0x0E: "VMADN", 0x0F: "VMADH",
    0x10: "VADD", 0x11: "VSUB", 0x13: "VABS", 0x14: "VADDC", 0x15: "VSUBC",
    0x1D: "VSAR",
    0x20: "VLT", 0x21: "VEQ", 0x22: "VNE", 0x23: "VGE", 0x24: "VCL",
    0x25: "VCH", 0x26: "VCR", 0x27: "VMRG",
    0x28: "VAND", 0x29: "VNAND", 0x2A: "VOR", 0x2B: "VNOR", 0x2C: "VXOR",
    0x2D: "VNXOR",
    0x30: "VRCP", 0x31: "VRCPL", 0x32: "VRCPH", 0x33: "VMOV",
    0x34: "VRSQ", 0x35: "VRSQL", 0x36: "VRSQH", 0x37: "VNOP",
}
_DIVIDE_FAMILY = (0x30, 0x31, 0x32, 0x34, 0x35, 0x36)
# plan 15-06: the functions that accept a destination element field of 8 to 15 on
# the v1.3 family (VRCP, VRCPL, VRCPH, VMOV); the VRSQ forms keep the refusal
_FAMILY_DESTINATION_FUNCTIONS = (0x30, 0x31, 0x32, 0x33)
_VMOV = 0x33
_VSAR = 0x1D
_VNOP = 0x37


def _ok(mn, field=""):
    return Verdict(ACCEPTED, mn, field, "")


def _no(mn, field, why):
    return Verdict(REFUSED, mn, field, why)


def _unspecified(mn, field, why):
    return Verdict(UNSPECIFIED, mn, field, why)


def _classify_special(w):
    funct = w & 63
    rs, rt, rd, shamt = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31
    if funct not in _SPECIAL:
        return _no("SPECIAL", "function=%d" % funct, "reserved-or-unsupported-special")
    mn, kind = _SPECIAL[funct]
    bad = {
        "shift": rs != 0,
        "varshift": shamt != 0,
        "jr": rt != 0 or rd != 0 or shamt != 0,
        "jalr": rt != 0 or shamt != 0,
        "alu": shamt != 0,
        "any": False,
    }[kind]
    if bad:
        return _no(mn, "reserved-bits", "reserved-field-combination")
    return _ok(mn)


def _classify_cop0(w, rdp_profile):
    rs, rd = (w >> 21) & 31, (w >> 11) & 31
    if w & 0x7FF:
        return _no("COP0", "reserved-low-bits", "cop0-reserved-low-bits")
    if rs == 0:
        mn = "MFC0"
    elif rs == 4:
        mn = "MTC0"
    else:
        return _no("COP0", "rs=%d" % rs, "cop0-unsupported-rs")
    if rd >= 16:
        return _no(mn, "register=%d" % rd, "cop0-register-out-of-range")
    if rd >= 8 and not rdp_profile:
        return _no(mn, "dp-register=%d" % rd, "dp-unavailable")
    if mn == "MTC0" and rd in (5, 6):
        return _no(mn, "register=%d" % rd, "cop0-read-only-register")
    return _ok(mn)


def _classify_cop2(w, family):
    rs, rd = (w >> 21) & 31, (w >> 11) & 31
    if (w >> 25) & 1:
        return _classify_vector_function(w, family)
    e = (w >> 7) & 15
    low = w & 0x7F
    if rs in (0, 4):
        mn = "MFC2" if rs == 0 else "MTC2"
        if low != 0:
            return _no(mn, "reserved-low-bits", "cop2-reserved-low-bits")
        if e & 1:
            return _no(mn, "element=%d" % e, "odd-element")
        return _ok(mn)
    if rs in (2, 6):
        mn = "CFC2" if rs == 2 else "CTC2"
        if low != 0:
            return _no(mn, "reserved-low-bits", "cop2-reserved-low-bits")
        if rd > 2:
            return _no(mn, "control-register=%d" % rd, "control-register-out-of-range")
        return _ok(mn)
    return _no("COP2", "rs=%d" % rs, "reserved-cop2-rs")


def _classify_vector_function(w, family):
    funct = w & 63
    e = (w >> 21) & 15
    de = (w >> 11) & 31
    if funct not in _VFUNC:
        return _no("COP2-VECTOR", "function=%d" % funct, "reserved-vector-function")
    mn = _VFUNC[funct]
    if funct == _VSAR:
        # raw element 0, 1, 2 read the accumulator slices; on the v1.3 family raw 8, 9
        # and 10 read the high, middle and low slices (plan 15-07); other values refuse
        if e > 2 and not (family and 8 <= e <= 10):
            return _no(mn, "raw-element=%d" % e, "vsar-element")
        return _ok(mn)
    if funct == _VNOP:
        return _ok(mn)
    if funct == _VMOV or funct in _DIVIDE_FAMILY:
        if de > 7 and not (family and de <= 15 and funct in _FAMILY_DESTINATION_FUNCTIONS):
            return _no(mn, "destination=%d" % de, "destination-lane")
    if e == 1:
        return _no(mn, "element=1", "reserved-selector")
    return _ok(mn)


def _element_rule_ok(rule, e):
    if rule == "any":
        return True
    if rule == "even":
        return e % 2 == 0
    if rule == "mul4":
        return e % 4 == 0
    if rule == "zero_or_eight":
        return e in (0, 8)
    if rule == "zero":
        return e == 0
    return None  # free: unspecified


def _classify_vmem(w, store, family):
    sub = (w >> 11) & 31
    e = (w >> 7) & 15
    if family and not store and sub == 3 and e == 4:
        return _ok("LDV")  # plan 15-06: LDV element 4 on the v1.3 family
    if sub >= 12 or sub not in _VMEM:
        return _no("SWC2" if store else "LWC2", "subopcode=%d" % sub, "reserved-subopcode")
    ld, st, rule = _VMEM[sub]
    mn = st if store else ld
    if mn is None:
        return _no("LWC2", "subopcode=%d" % sub, "reserved-subopcode")
    verdict = _element_rule_ok(rule, e)
    if verdict is None:
        if e == 0:
            return _ok(mn)
        return _unspecified(mn, "element=%d" % e, "specification-silent-element")
    if not verdict:
        return _no(mn, "element=%d" % e, "element")
    return _ok(mn)


def classify(word, rdp_profile=True, family=True):
    """Classify one 32-bit instruction word (an int) against the authored table."""
    w = word & 0xFFFFFFFF
    op = w >> 26
    if op == 0:
        return _classify_special(w)
    if op == 1:
        rt = (w >> 16) & 31
        if rt in _REGIMM:
            return _ok(_REGIMM[rt])
        return _no("REGIMM", "rt=%d" % rt, "reserved-regimm")
    if op in _PRIMARY:
        return _ok(_PRIMARY[op])
    if op == 16:
        return _classify_cop0(w, rdp_profile)
    if op == 18:
        return _classify_cop2(w, family)
    if op == 50:
        return _classify_vmem(w, False, family)
    if op == 58:
        return _classify_vmem(w, True, family)
    return _no("PRIMARY", "opcode=%d" % op, "unsupported-primary-opcode")


def classify_empty(word, rdp_profile=True, family=True):
    """The empty table of the RED run: nothing is classified."""
    return Verdict(UNCLASSIFIED, "", "", "empty-table")
