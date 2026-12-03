#!/usr/bin/env python3
"""[TEMP] Test scaffolding: writes Code/Tests/retail_reference/strict_doubles.inc.

Strict test doubles for the engine interfaces the open2 object records talk to. Each double derives
from the tree's real interface class and overrides EVERY virtual member (the IBase quartet included,
destructors excluded); each override records an "unconfigured <Interface>::<method>" entry in the
case's one ordered call trace and returns a value-initialised result. No retail record contains an
"unconfigured" entry, so any such call fails the case. Adapters derive from these doubles and
override only the slots the record's fake objects configured, with the record's answers.

The member list is read from the interface headers themselves, so a header change shows up as a
compile error (a missed or mistyped override fails `override`) or as a regenerated diff.

    python3 tools/retail_reference/gen_strict_doubles.py [--check]
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "Code", "Tests", "retail_reference", "strict_doubles.inc")

# (double name, qualified interface, header, class head regex)
INTERFACES = [
    ("StrictIObject", "dice::hfe::world::IObject", "Code/BF2/Game/Objects/IObject.h",
     r"class\s+IObject\s*:\s*public\s+IPersistant\s*\{"),
    ("StrictIObjectTemplate", "dice::hfe::world::IObjectTemplate", "Code/BF2/Game/Objects/IObjectTemplate.h",
     r"class\s+IObjectTemplate\s*:\s*public\s+IPersistant\s*\{"),
    ("StrictIEngineTemplate", "dice::hfe::world::IEngineTemplate", "Code/BF2/Game/Objects/EngineTemplate.h",
     r"class\s+IEngineTemplate\s*:\s*public\s+IBase\s*\{"),
    ("StrictIProjectileObject", "dice::hfe::world::IProjectileObject",
     "Code/BF2/Game/Objects/Projectiles/IProjectileObject.h",
     r"class\s+IProjectileObject\s*:\s*public\s+IBase\s*\{"),
    ("StrictICollisionMesh", "dice::hfe::world::ICollisionMesh", "Code/BF2/Physics/ICollisionMesh.h",
     r"class\s+ICollisionMesh\s*:\s*public\s+IBase\s*\{"),
    ("StrictIPhysicsNode", "dice::hfe::world::IPhysicsNode", "Code/BF2/Physics/IPhysicsNode.h",
     r"class\s+IPhysicsNode\s*:\s*public\s+IBase\s*\{"),
    ("StrictIHeightmapCluster", "dice::hfe::world::IHeightmapCluster", "Code/BF2/Physics/HeightmapCluster.h",
     r"class\s+IHeightmapCluster\s*:\s*public\s+IBase\s*\{"),
    ("StrictIControlMapManager", "dice::hfe::io::IControlMapManager", "Code/BF2/IO/Input/Input.h",
     r"class\s+IControlMapManager\s*:\s*public\s+IBase\s*\{"),
    ("StrictIInputDeviceManager", "dice::hfe::io::IInputDeviceManager", "Code/BF2/IO/Input/Input.h",
     r"class\s+IInputDeviceManager\s*:\s*public\s+IBase\s*\{"),
    ("StrictIGame", "dice::hfe::IGame", "Code/BF2/Game/IGame.h", r"class\s+IGame\s*:\s*public\s+IBase\s*\{"),
    # No IBase base (the quartet is added only to classes whose head names IBase/IPersistant).
    ("StrictIParticleSystemInstance", "dice::hfe::geom::IParticleSystemInstance",
     "Code/BF2/Geom/ParticleSystem/ParticleSystemManager.h", r"class\s+IParticleSystemInstance\s*\{"),
    # IAdvancedInputDevice : IInputDevice : IBase - the intermediate interface's members as well.
    ("StrictIAdvancedInputDevice", "dice::hfe::io::IAdvancedInputDevice", "Code/BF2/IO/Input/Input.h",
     r"class\s+IAdvancedInputDevice\s*:\s*public\s+IInputDevice\s*\{",
     [("Code/BF2/IO/Input/Input.h", r"class\s+IInputDevice\s*:\s*public\s+IBase\s*\{")]),
]
IBASE = ("Code/BF2/Core/IBase.h", r"class\s+IBase\s*\{")

# Trapping subclasses of real engine classes: every virtual reachable through the class (its own and
# every base's, most-derived declaration first) is overridden. Armed, a call records
# [label, "unconfigured <Class>::<method>"] and returns a value-initialised result; unarmed, a call
# aborts (the constructor runs under the class's own vtable, so only code that runs after it can
# reach these overrides). Used where a record's fixture was plain memory without a vtable.
TRAPS = [
    ("TrapSettingsRepostitory", "dice::hfe::SettingsRepostitory", "", "", [
         ("Code/BF2/Core/SettingsRepostitory.h", r"class\s+SettingsRepostitory\s*\{"),
     ]),
    ("TrapGenericProjectile", "dice::hfe::world::GenericProjectile", "const GenericProjectileTemplate* objectTemplate",
     "objectTemplate", [
         ("Code/BF2/Game/Objects/Projectiles/GenericProjectile.h", r"class\s+GenericProjectile\s*:[^{]*\{"),
         ("Code/BF2/Game/Objects/Base/Bundle.h", r"class\s+Bundle\s*:\s*public\s+SimpleObject\s*\{"),
         ("Code/BF2/Game/Objects/Base/SimpleObject.h", r"class\s+SimpleObject\s*:\s*public\s+Object\s*\{"),
         ("Code/BF2/Game/Objects/Object.h", r"class\s+Object\s*:[^{]*\{"),
         ("Code/BF2/Game/Objects/IObject.h", r"class\s+IObject\s*:\s*public\s+IPersistant\s*\{"),
         ("Code/BF2/Game/Objects/Projectiles/IProjectileObject.h", r"class\s+IProjectileObject\s*:\s*public\s+IBase\s*\{"),
         ("Code/BF2/IO/Console/IConsoleSaveable.h", r"class\s+IConsoleSaveable\s*:\s*public\s+IBase\s*\{"),
         ("Code/BF2/Sound/ISoundNode.h", r"class\s+ISoundNode\s*\{"),
         IBASE,
     ]),
    # arith.effectSpeed: the retail bundle was a fake object whose every slot recorded a call.
    ("TrapEffectBundle", "dice::hfe::world::EffectBundle", "const EffectBundleTemplate* objectTemplate",
     "objectTemplate", [
         ("Code/BF2/Game/Objects/Fx/EffectBundle.h", r"class\s+EffectBundle\s*:[^{]*\{"),
         ("Code/BF2/Game/Objects/Base/Bundle.h", r"class\s+Bundle\s*:\s*public\s+SimpleObject\s*\{"),
         ("Code/BF2/Game/Objects/Base/SimpleObject.h", r"class\s+SimpleObject\s*:\s*public\s+Object\s*\{"),
         ("Code/BF2/Game/Objects/Object.h", r"class\s+Object\s*:[^{]*\{"),
         ("Code/BF2/Game/Objects/IObject.h", r"class\s+IObject\s*:\s*public\s+IPersistant\s*\{"),
         ("Code/BF2/IO/Console/IConsoleSaveable.h", r"class\s+IConsoleSaveable\s*:\s*public\s+IBase\s*\{"),
         ("Code/BF2/Sound/ISoundNode.h", r"class\s+ISoundNode\s*\{"),
         ("Code/BF2/Game/Objects/Fx/IEffectController.h", r"class\s+IEffectController\s*\{"),
         IBASE,
     ]),
]

BUILTIN = {"int", "char", "long", "short", "float", "double", "bool", "unsigned", "signed", "void"}


def param_type(param):
    """The parameter's type with its name removed (heuristic: a trailing identifier after a type)."""
    tokens = re.findall(r"[A-Za-z_]\w*|::|[&*<>,]|\S", param)
    if len(tokens) > 1 and re.match(r"[A-Za-z_]\w*$", tokens[-1]) and tokens[-1] not in BUILTIN \
            and tokens[-2] not in ("::", "const", "unsigned", "signed", "struct", "class", "enum"):
        tokens = tokens[:-1]
    text = " ".join(tokens)
    return re.sub(r"\s*(::|[*&<>,])\s*", lambda m: m.group(1) + (" " if m.group(1) == "," else ""), text)


def type_key(param):
    """param_type without namespace qualifiers: the same parameter spelled in two headers."""
    return re.sub(r"\w+::", "", param_type(param))


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"//[^\n]*", " ", text)


def class_body(path, head):
    text = strip_comments(open(os.path.join(ROOT, path)).read())
    m = re.search(head, text)
    if not m:
        raise SystemExit("class head not found in %s" % path)
    depth, i = 1, m.end()
    while depth:
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
    return text[m.end():i - 1]


def matching(text, i, open_ch, close_ch):
    depth = 0
    while True:
        if text[i] == open_ch:
            depth += 1
        elif text[i] == close_ch:
            depth -= 1
            if depth == 0:
                return i
        i += 1


def split_top(text, sep):
    parts, depth, cur = [], 0, ""
    for ch in text:
        if ch in "(<":
            depth += 1
        elif ch in ")>":
            depth -= 1
        if ch == sep and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur)
    return parts


def virtuals(body):
    out = []
    for m in re.finditer(r"\bvirtual\b", body):
        start = m.end()
        paren = body.index("(", start)
        close = matching(body, paren, "(", ")")
        head = " ".join(body[start:paren].split())
        name = head.split()[-1] if head else ""
        if name.startswith("~") or not head:
            continue
        ret = head[: -len(name)].strip()
        params = [" ".join(p.split()) for p in split_top(body[paren + 1:close], ",")]
        params = [split_top(p, "=")[0].strip() for p in params]
        tail = body[close + 1:]
        qual = re.match(r"\s*(const)?", tail).group(1) or ""
        out.append((ret, name, params, qual))
    return out


def emit():
    lines = [
        "// [TEMP] Test scaffolding. GENERATED by tools/retail_reference/gen_strict_doubles.py from the",
        "// interface headers named below; do not edit by hand. Included by server_open2_doubles.inc.",
        "//",
        "// Every virtual member of each interface is overridden (destructors excluded). An override",
        "// records [label, \"unconfigured <Interface>::<method>\"] in the case's ordered trace and returns",
        "// a value-initialised result; no retail record contains such an entry, so the case fails.",
        "",
    ]
    base = virtuals(class_body(*IBASE))
    for entry in INTERFACES:
        double, iface, header, head = entry[:4]
        members = (base if ("IBase" in head or "IPersistant" in head or len(entry) > 4) else []) + \
            virtuals(class_body(header, head))
        for base_header, base_head in (entry[4] if len(entry) > 4 else []):
            members += virtuals(class_body(base_header, base_head))
        # An interface that redeclares a base's member (IGame repeats the IBase quartet): one override.
        unique, keys = [], set()
        for ret, name, params, qual in members:
            key = (name, tuple(type_key(p) for p in params), qual)
            if key not in keys:
                keys.add(key)
                unique.append((ret, name, params, qual))
        members = unique
        short = iface.split("::")[-1]
        names = [n for _, n, _, _ in members]
        lines.append("// %s (%s): %d virtual members" % (iface, header, len(members)))
        lines.append("class %s : public %s" % (double, iface))
        lines.append("{")
        lines.append("public:")
        lines.append("    %s(RrTrace& trace, const char* label) : m_rrTrace(&trace), m_rrLabel(label) {}" % double)
        lines.append("    const char* rrLabel() const { return m_rrLabel; }")
        lines.append("    RrTrace& rrTrace() const { return *m_rrTrace; }")
        seen = {}
        for ret, name, params, qual in members:
            seen[name] = seen.get(name, 0) + 1
            tag = "%s::%s" % (short, name)
            if names.count(name) > 1:
                tag += "#%d" % seen[name]
            sig = "%s %s(%s)%s override" % (ret, name, ", ".join(params), " const" if qual else "")
            if ret == "void":
                body = "{ m_rrTrace->unconfigured(m_rrLabel, \"%s\"); }" % tag
            else:
                body = "{ m_rrTrace->unconfigured(m_rrLabel, \"%s\"); return rrValue<%s>(); }" % (tag, ret)
            lines.append("    %s %s" % (sig, body))
        lines.append("private:")
        lines.append("    RrTrace* m_rrTrace;")
        lines.append("    const char* m_rrLabel;")
        lines.append("};")
        lines.append("")
    for double, klass, ctor_params, ctor_args, sources in TRAPS:
        members, keys = [], set()
        for header, head in sources:
            for ret, name, params, qual in virtuals(class_body(header, head)):
                key = (name, tuple(type_key(p) for p in params), qual)
                if key not in keys:
                    keys.add(key)
                    members.append((ret, name, params, qual))
        short = klass.split("::")[-1]
        lines.append("// %s and all its bases: %d distinct virtual members (destructors excluded)" % (klass, len(members)))
        lines.append("class %s : public %s" % (double, klass))
        lines.append("{")
        lines.append("public:")
        lines.append("    %s(%s) : %s(%s), m_rrTrace(0), m_rrLabel(0) {}" % (double, ctor_params, klass, ctor_args)
                     if ctor_params else "    %s() : m_rrTrace(0), m_rrLabel(0) {}" % double)
        lines.append("    void rrArm(RrTrace* trace, const char* label) { m_rrTrace = trace; m_rrLabel = label; }")
        lines.append("    void rrTrap(const char* method) const { if (!m_rrTrace) std::abort(); m_rrTrace->unconfigured(m_rrLabel, method); }")
        for ret, name, params, qual in members:
            tag = "%s::%s(%s)" % (short, name, ", ".join(param_type(p) for p in params))
            sig = "%s %s(%s)%s override" % (ret, name, ", ".join(params), " const" if qual else "")
            if ret == "void":
                body = "{ rrTrap(\"%s\"); }" % tag
            else:
                body = "{ rrTrap(\"%s\"); return rrValue<%s>(); }" % (tag, ret)
            lines.append("    %s %s" % (sig, body))
        lines.append("private:")
        lines.append("    RrTrace* m_rrTrace;")
        lines.append("    const char* m_rrLabel;")
        lines.append("};")
        lines.append("")
    return "\n".join(lines)


if __name__ == "__main__":
    text = emit()
    if "--check" in sys.argv:
        current = open(OUT).read() if os.path.exists(OUT) else ""
        if current != text:
            sys.exit("strict_doubles.inc is out of date: rerun tools/retail_reference/gen_strict_doubles.py")
        sys.exit(0)
    open(OUT, "w").write(text)
    print("wrote", OUT)
