#!/usr/bin/env python3
"""Cross-check the ARXML model against the hand-written RTE headers.

Checks (all derived from arxml/*.arxml, compared with include/):
  1. Every runnable SYMBOL is declared in include/rte/Rte_<Swc>.h.
  2. Every data read/write access and synchronous server call point maps to an
     RTE API  Rte_Read|Write|Call_<Swc>_<Port>_<Element|Operation>  declared in
     Rte_<Swc>.h -- and the header declares no API without an access point.
  3. Every implementation data type has a typedef in include/Rte_Type.h,
     record members appear in the same order, TEXTTABLE / BITFIELD_TEXTTABLE
     symbols are defined with the same value, and every ApplicationError has a
     RTE_E_<Interface>_<Error> macro with the ARXML error code.
  4. Assembly connectors only connect ports typed by the same interface.

Only the Python standard library is used. Exit code 0 = consistent.
"""
import pathlib
import re
import sys
import xml.etree.ElementTree as ET

NS = {"ar": "http://autosar.org/schema/r4.0"}


def q(tag):
    return "{%s}%s" % (NS["ar"], tag)


def text(elem, path):
    found = elem.find(path, NS)
    return found.text.strip() if found is not None and found.text else None


def last(ref):
    return ref.rsplit("/", 1)[-1]


class Model:
    def __init__(self, files):
        self.swcs = {}          # swc name -> dict(runnables=set, apis=set)
        self.port_ifs = {}      # "/path/Swc/Port" -> interface path
        self.idts = {}          # name -> element
        self.compu = {}         # path -> element
        self.app_errors = {}    # (interface, error) -> code
        self.connectors = []    # (name, provider port path, requester port path)
        for f in files:
            root = ET.parse(f).getroot()
            self._scan_packages(root, "")

    def _scan_packages(self, elem, path):
        for pkg in elem.findall("ar:AR-PACKAGES/ar:AR-PACKAGE", NS):
            ppath = path + "/" + text(pkg, "ar:SHORT-NAME")
            elements = pkg.find("ar:ELEMENTS", NS)
            if elements is not None:
                for e in elements:
                    self._element(e, ppath)
            self._scan_packages(pkg, ppath)

    def _element(self, e, ppath):
        tag = e.tag.split("}")[1]
        name = text(e, "ar:SHORT-NAME")
        epath = ppath + "/" + name
        if tag.endswith("-SW-COMPONENT-TYPE"):
            for port in e.findall("ar:PORTS/*", NS):
                pname = text(port, "ar:SHORT-NAME")
                iface = text(port, "ar:PROVIDED-INTERFACE-TREF") or text(port, "ar:REQUIRED-INTERFACE-TREF")
                self.port_ifs[epath + "/" + pname] = iface
            if tag == "COMPOSITION-SW-COMPONENT-TYPE":
                self._composition(e)
            else:
                self._atomic(name, e)
        elif tag == "IMPLEMENTATION-DATA-TYPE":
            self.idts[name] = e
        elif tag == "COMPU-METHOD":
            self.compu[epath] = e
        elif tag == "CLIENT-SERVER-INTERFACE":
            for err in e.findall("ar:POSSIBLE-ERRORS/ar:APPLICATION-ERROR", NS):
                self.app_errors[(name, text(err, "ar:SHORT-NAME"))] = int(text(err, "ar:ERROR-CODE"))

    def _atomic(self, swc, e):
        info = self.swcs.setdefault(swc, {"runnables": set(), "apis": set()})
        for run in e.iter(q("RUNNABLE-ENTITY")):
            info["runnables"].add(text(run, "ar:SYMBOL"))
            for kind, tagname in (("Read", "DATA-READ-ACCESSS"), ("Write", "DATA-WRITE-ACCESSS")):
                for iref in run.findall("ar:%s/ar:VARIABLE-ACCESS/ar:ACCESSED-VARIABLE/ar:AUTOSAR-VARIABLE-IREF" % tagname, NS):
                    port = last(text(iref, "ar:PORT-PROTOTYPE-REF"))
                    elem = last(text(iref, "ar:TARGET-DATA-PROTOTYPE-REF"))
                    info["apis"].add("Rte_%s_%s_%s_%s" % (kind, swc, port, elem))
            for iref in run.findall("ar:SERVER-CALL-POINTS/*/ar:OPERATION-IREF", NS):
                port = last(text(iref, "ar:CONTEXT-R-PORT-REF"))
                op = last(text(iref, "ar:TARGET-REQUIRED-OPERATION-REF"))
                info["apis"].add("Rte_Call_%s_%s_%s" % (swc, port, op))

    def _composition(self, e):
        protos = {}
        for p in e.findall("ar:COMPONENTS/ar:SW-COMPONENT-PROTOTYPE", NS):
            protos[text(p, "ar:SHORT-NAME")] = text(p, "ar:TYPE-TREF")
        for c in e.findall("ar:CONNECTORS/ar:ASSEMBLY-SW-CONNECTOR", NS):
            prov = c.find("ar:PROVIDER-IREF", NS)
            req = c.find("ar:REQUESTER-IREF", NS)
            pp = protos[last(text(prov, "ar:CONTEXT-COMPONENT-REF"))] + "/" + last(text(prov, "ar:TARGET-P-PORT-REF"))
            rp = protos[last(text(req, "ar:CONTEXT-COMPONENT-REF"))] + "/" + last(text(req, "ar:TARGET-R-PORT-REF"))
            self.connectors.append((text(c, "ar:SHORT-NAME"), pp, rp))


def strip_comments(src):
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    return re.sub(r"//[^\n]*", "", src)


def main(root):
    root = pathlib.Path(root)
    model = Model(sorted((root / "arxml").glob("*.arxml")))
    errors = []

    # 1 + 2: runnables and RTE API per SWC
    for swc, info in sorted(model.swcs.items()):
        header = root / "include" / "rte" / ("Rte_%s.h" % swc)
        if not header.exists():
            errors.append("%s: header %s missing" % (swc, header.name))
            continue
        src = strip_comments(header.read_text())
        declared_api = set(re.findall(r"\b(Rte_(?:Read|Write|Call)_%s_\w+)\s*\(" % re.escape(swc), src))
        for r in sorted(info["runnables"]):
            if not re.search(r"\b%s\s*\(" % re.escape(r), src):
                errors.append("%s: runnable %s not declared in %s" % (swc, r, header.name))
        for api in sorted(info["apis"] - declared_api):
            errors.append("%s: access point needs %s, not declared in %s" % (swc, api, header.name))
        for api in sorted(declared_api - info["apis"]):
            errors.append("%s: %s declared in %s without ARXML access point" % (swc, api, header.name))

    # 3: data types
    rte_type = strip_comments((root / "include" / "Rte_Type.h").read_text())
    macros = {m.group(1): int(m.group(2), 0)
              for m in re.finditer(r"#define\s+(\w+)\s+\(\(\w+\)\s*(-?(?:0x[0-9A-Fa-f]+|\d+))U?\)", rte_type)}
    structs = {m.group(2): m.group(1)
               for m in re.finditer(r"typedef\s+struct\s*\{(.*?)\}\s*(\w+)\s*;", rte_type, flags=re.S)}
    builtin = {"boolean", "uint8", "uint16", "uint32", "sint8", "sint16", "sint32"}
    for name, idt in sorted(model.idts.items()):
        category = text(idt, "ar:CATEGORY")
        if category == "STRUCTURE":
            if name not in structs:
                errors.append("Rte_Type.h: struct %s missing" % name)
                continue
            arxml_members = [text(s, "ar:SHORT-NAME") for s in idt.findall("ar:SUB-ELEMENTS/ar:IMPLEMENTATION-DATA-TYPE-ELEMENT", NS)]
            c_members = re.findall(r"\w+\s+(\w+)\s*;", structs[name])
            if arxml_members != c_members:
                errors.append("Rte_Type.h: %s members %s != ARXML %s" % (name, c_members, arxml_members))
        elif name not in builtin and not re.search(r"typedef\s+\w+\s+%s\s*;" % re.escape(name), rte_type):
            errors.append("Rte_Type.h: typedef %s missing" % name)

        cm_ref = idt.find(".//ar:COMPU-METHOD-REF", NS)
        if cm_ref is None:
            continue
        cm = model.compu[cm_ref.text.strip()]
        cm_cat = text(cm, "ar:CATEGORY")
        for scale in cm.findall(".//ar:COMPU-SCALE", NS):
            symbol = text(scale, "ar:SYMBOL")
            if symbol is None:
                continue
            if cm_cat == "TEXTTABLE":
                macro, value = symbol, int(text(scale, "ar:LOWER-LIMIT"), 0)
            elif cm_cat == "BITFIELD_TEXTTABLE":
                macro, value = symbol + "_BflMask", int(text(scale, "ar:MASK"), 0)
            else:
                continue
            if macros.get(macro) != value:
                errors.append("Rte_Type.h: %s should be %d (is %s)" % (macro, value, macros.get(macro)))

    for (iface, err), code in sorted(model.app_errors.items()):
        macro = "RTE_E_%s_%s" % (iface, err)
        if macros.get(macro) != code:
            errors.append("Rte_Type.h: %s should be %d (is %s)" % (macro, code, macros.get(macro)))

    # 4: connector compatibility
    for name, pp, rp in model.connectors:
        if model.port_ifs.get(pp) != model.port_ifs.get(rp):
            errors.append("connector %s: %s (%s) vs %s (%s)" % (name, pp, model.port_ifs.get(pp), rp, model.port_ifs.get(rp)))

    n_api = sum(len(i["apis"]) for i in model.swcs.values())
    n_run = sum(len(i["runnables"]) for i in model.swcs.values())
    print("checked %d SWCs, %d runnables, %d RTE APIs, %d data types, %d application errors, %d connectors"
          % (len(model.swcs), n_run, n_api, len(model.idts), len(model.app_errors), len(model.connectors)))
    for e in errors:
        print("ERROR:", e)
    print("OK" if not errors else "%d inconsistencies" % len(errors))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parent.parent))
