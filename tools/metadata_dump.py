#!/usr/bin/env python3
#=========================================================================
# Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#=========================================================================
"""Dump the COMO metadata carried by a component, for humans and for AI.

`cdlc -ComoMetadataReader <file.so>` prints the metadata of a component, but
it needs the matching `cdlc` binary of the target architecture and its output
is a raw field by field transcription of the C structures. This tool reads the
same metadata straight out of the ELF file with the standard library only, so
it works on any host and on any of the cross built components, and it renders
the metadata the way a caller of the component needs it: resolved type names,
method signatures with the direction of every parameter, coclass/interface
relations.

Where the metadata comes from
-----------------------------
`cdlc` compiles the .cdl files into a `como::MetaComponent` and writes it into
the `.metadata` section as a

    struct __MetadataWrapper__ {
        size_t          mSize;      // the size of mMetadata
        unsigned char   mMetadata[mSize];
    };

Every pointer of every `MetaXxx` structure inside `mMetadata` is stored as an
offset relative to the first byte of `MetaComponent` - that is what
`MetadataSerializer::SerializeAdjust()` does - so the whole metadata is
position independent and can be read without loading the component.

What can be produced
--------------------
    --format json    the complete model, machine readable (the default)
    --format md      markdown: overview, one section per namespace, signatures
    --format cdl     a CCDL like reconstruction of the declarations
    --format text    an indented tree, close to `cdlc -ComoMetadataReader`
    --format names   only the names, one per line, for grep and for context

Filtering matters: libcore carries several hundred interfaces, and a dump that
does not fit into a prompt is a dump nobody reads. `--namespace`, `--coclass`,
`--interface` and `--grep` narrow the dump down before it is rendered.

usage:
    python3 tools/metadata_dump.py [file.so ...]
    python3 tools/metadata_dump.py --format cdl --namespace como.text
    python3 tools/metadata_dump.py --coclass CDecimalFormat
    python3 tools/metadata_dump.py --format md --out docs/libcore_api.md
    python3 tools/metadata_dump.py --check
"""

import argparse
import json
import os
import re
import struct
import sys

COMO_MAGIC = 0x12E20FD

# como::TypeKind, see como/runtime/type/comotypekind.h
TYPE_KINDS = (
    "Unknown", "Char", "Byte", "Short", "Integer", "Long", "Float", "Double",
    "Boolean", "String", "CoclassID", "ComponentID", "InterfaceID", "HANDLE",
    "ECode", "Enum", "Array", "Interface", "Coclass", "Triple", "TypeKind",
)

# como::MetaType::mProperties
TYPE_POINTER = 0x01
TYPE_REFERENCE = 0x02
TYPE_EXTERNAL = 0x80
# An external type of the COMO runtime itself: the name of the module is kept
# in the metadata but it says nothing a caller of the component needs.
TYPE_COMO_INSIDE_EXTERNAL = 0x10

# como::MetaParameter::mProperties
PARAMETER_IN = 0x01
PARAMETER_OUT = 0x02
PARAMETER_CALLEE = 0x04
PARAMETER_VALUE_DEFAULT = 0x08

# como::MetaMethod::mProperties
METHOD_DELETED = 0x01

# como::MetaCoclass::mProperties
COCLASS_CONSTRUCTOR_DEFAULT = 0x01
COCLASS_CONSTRUCTOR_DELETED = 0x02

# como::MetaValue::mProperties
VALUE_RADIX_MASK = 0x0F
VALUE_SCIENTIFIC_NOTATION = 0x10
VALUE_POSITIVE_INFINITY = 0x20
VALUE_NEGATIVE_INFINITY = 0x40
VALUE_NAN = 0x80

# The component that is dumped when no file is named.
DEFAULT_COMPONENT = "bin/target/como.linux.x64.rls/libcore.so"


class MetadataError(Exception):
    """The file is not a component, or its metadata is damaged."""


# ---------------------------------------------------------------------------
# ELF reader
# ---------------------------------------------------------------------------

class Elf(object):
    """Just enough of ELF to find a section by name. Handles both classes and
    both byte orders, so that a component cross built for another architecture
    can be read on this host."""

    def __init__(self, data):
        if len(data) < 64 or data[:4] != b"\x7fELF":
            raise MetadataError("not an ELF file")
        self.data = data
        self.bits = 64 if data[4] == 2 else 32
        self.endian = "<" if data[5] == 1 else ">"
        if self.bits == 64:
            (self.e_shoff,) = struct.unpack_from(self.endian + "Q", data, 0x28)
            self.e_shentsize, self.e_shnum, self.e_shstrndx = \
                struct.unpack_from(self.endian + "HHH", data, 0x3A)
            self.sh_format = self.endian + "IIQQQQIIQQ"
        else:
            (self.e_shoff,) = struct.unpack_from(self.endian + "I", data, 0x20)
            self.e_shentsize, self.e_shnum, self.e_shstrndx = \
                struct.unpack_from(self.endian + "HHH", data, 0x2E)
            self.sh_format = self.endian + "10I"
        self.sections = self._read_sections()

    def _read_sections(self):
        result = []
        for index in range(self.e_shnum):
            offset = self.e_shoff + index * self.e_shentsize
            if offset + struct.calcsize(self.sh_format) > len(self.data):
                raise MetadataError("the section table runs past the end "
                                    "of the file")
            fields = struct.unpack_from(self.sh_format, self.data, offset)
            result.append({"name": fields[0],
                           "offset": fields[4],
                           "size": fields[5]})
        if self.e_shstrndx < len(result):
            table = result[self.e_shstrndx]
            strings = self.data[table["offset"]:table["offset"] + table["size"]]
            for section in result:
                section["name"] = self._string(strings, section["name"])
        return result

    @staticmethod
    def _string(blob, offset):
        if offset >= len(blob):
            return ""
        end = blob.find(b"\0", offset)
        if end == -1:
            end = len(blob)
        return blob[offset:end].decode("utf-8", "replace")

    def section(self, name):
        for section in self.sections:
            if section["name"] == name:
                return self.data[section["offset"]:
                                  section["offset"] + section["size"]]
        return None


# ---------------------------------------------------------------------------
# C structure layout
# ---------------------------------------------------------------------------

class Layout(object):
    """Compute the offsets of a C structure the way the compiler does, for a
    given pointer size."""

    def __init__(self, pointer):
        self.pointer = pointer
        self.offset = 0
        self.alignment = 1
        self.fields = {}

    def _place(self, size, alignment):
        self.offset = (self.offset + alignment - 1) // alignment * alignment
        at = self.offset
        self.offset = at + size
        self.alignment = max(self.alignment, alignment)
        self.fields["_size"] = self.offset
        return at

    def pointer_field(self, name):
        self.fields[name] = self._place(self.pointer, self.pointer)
        return self

    def int_field(self, name):
        self.fields[name] = self._place(4, 4)
        return self

    def usize_field(self, name):
        self.fields[name] = self._place(self.pointer, self.pointer)
        return self

    def uuid_field(self, name):
        self.fields[name] = self._place(16, 4)
        return self

    def byte_field(self, name):
        self.fields[name] = self._place(1, 1)
        return self

    def value_field(self, name):
        # MetaValue is an 8 byte union followed by unsigned char mProperties.
        # The alignment of the union is that of `long long`, which is 8 on the
        # 64 bit targets and 4 on the 32 bit ones.
        alignment = 8 if self.pointer == 8 else 4
        self.offset = (self.offset + alignment - 1) // alignment * alignment
        self.fields[name] = self.offset
        self.fields[name + ".properties"] = self.offset + 8
        self.offset = (self.offset + 9 + alignment - 1) // alignment * alignment
        self.alignment = max(self.alignment, alignment)
        return self

    def size(self):
        return (self.offset + self.alignment - 1) // self.alignment \
               * self.alignment


def struct_layouts(pointer):
    """The offsets of every MetaXxx structure, keyed by the C type name."""
    def build(fill):
        layout = Layout(pointer)
        fill(layout)
        return layout

    meta_value = build(lambda l: l.value_field("mValue"))

    return {
        "MetaComponent": build(lambda l: l.int_field("mMagic")
                                          .usize_field("mSize")
                                          .uuid_field("mUuid")
                                          .pointer_field("mName")
                                          .pointer_field("mUri")
                                          .pointer_field("mStrContractBlock")
                                          .int_field("mNamespaceNumber")
                                          .int_field("mConstantNumber")
                                          .int_field("mCoclassNumber")
                                          .int_field("mEnumerationNumber")
                                          .int_field("mExternalEnumerationNumber")
                                          .int_field("mInterfaceNumber")
                                          .int_field("mExternalInterfaceNumber")
                                          .int_field("mTypeNumber")
                                          .pointer_field("mGlobalNamespace")
                                          .pointer_field("mConstants")
                                          .pointer_field("mCoclasses")
                                          .pointer_field("mEnumerations")
                                          .pointer_field("mInterfaces")
                                          .pointer_field("mTypes")
                                          .pointer_field("mStringPool")),
        "MetaNamespace": build(lambda l: l.pointer_field("mName")
                                          .int_field("mInterfaceWrappedIndex")
                                          .int_field("mNamespaceNumber")
                                          .int_field("mConstantNumber")
                                          .int_field("mCoclassNumber")
                                          .int_field("mEnumerationNumber")
                                          .int_field("mExternalEnumerationNumber")
                                          .int_field("mInterfaceNumber")
                                          .int_field("mExternalInterfaceNumber")
                                          .pointer_field("mNamespaces")
                                          .pointer_field("mConstantIndexes")
                                          .pointer_field("mCoclassIndexes")
                                          .pointer_field("mEnumerationIndexes")
                                          .pointer_field("mInterfaceIndexes")),
        "MetaConstant": build(lambda l: l.pointer_field("mName")
                                         .pointer_field("mNamespace")
                                         .int_field("mTypeIndex")
                                         .value_field("mValue")),
        "MetaCoclass": build(lambda l: l.uuid_field("mUuid")
                                        .pointer_field("mName")
                                        .pointer_field("mNamespace")
                                        .int_field("mInterfaceNumber")
                                        .int_field("mConstantNumber")
                                        .pointer_field("mInterfaceIndexes")
                                        .pointer_field("mConstants")
                                        .pointer_field("mFuncSafetySetting")
                                        .pointer_field("mStrContractBlock")
                                        .byte_field("mProperties")),
        "MetaEnumeration": build(lambda l: l.pointer_field("mName")
                                            .pointer_field("mNamespace")
                                            .int_field("mEnumeratorNumber")
                                            .pointer_field("mEnumerators")
                                            .byte_field("mProperties")),
        "MetaEnumerator": build(lambda l: l.pointer_field("mName")
                                           .int_field("mValue")),
        "MetaInterface": build(lambda l: l.uuid_field("mUuid")
                                          .pointer_field("mName")
                                          .pointer_field("mNamespace")
                                          .pointer_field("mStrContractBlock")
                                          .int_field("mBaseInterfaceIndex")
                                          .int_field("mOuterInterfaceIndex")
                                          .int_field("mNestedInterfaceNumber")
                                          .int_field("mConstantNumber")
                                          .int_field("mMethodNumber")
                                          .pointer_field("mNestedInterfaceIndexes")
                                          .pointer_field("mConstants")
                                          .pointer_field("mMethods")
                                          .byte_field("mProperties")),
        "MetaMethod": build(lambda l: l.pointer_field("mName")
                                       .pointer_field("mSignature")
                                       .pointer_field("mStrContractBlock")
                                       .int_field("mReturnTypeIndex")
                                       .int_field("mParameterNumber")
                                       .pointer_field("mParameters")
                                       .byte_field("mProperties")),
        "MetaParameter": build(lambda l: l.pointer_field("mName")
                                          .int_field("mTypeIndex")
                                          .byte_field("mProperties")),
        "MetaType": build(lambda l: l.int_field("mKind")
                                     .int_field("mIndex")
                                     .byte_field("mProperties")),
        "_MetaValue": meta_value,
    }


# ---------------------------------------------------------------------------
# Metadata reader
# ---------------------------------------------------------------------------

class Cursor(object):
    """Read the fields of one MetaXxx structure. Every offset it is given is
    relative to the first byte of the MetaComponent."""

    def __init__(self, blob, base, endian, pointer, layouts):
        self.blob = blob
        self.base = base
        self.endian = endian
        self.pointer_size = pointer
        self.layouts = layouts

    def _require(self, offset, size, what):
        if offset < 0 or offset + size > len(self.blob):
            raise MetadataError("%s: the offset %d (+%d) is outside of the "
                                "metadata of %d bytes"
                                % (what, offset, size, len(self.blob)))
        return self.base + offset

    def int32(self, offset, what="int"):
        at = self._require(offset, 4, what)
        return struct.unpack_from(self.endian + "i", self.blob, at)[0]

    def usize(self, offset, what="usize"):
        at = self._require(offset, self.pointer_size, what)
        if self.pointer_size == 8:
            return struct.unpack_from(self.endian + "Q", self.blob, at)[0]
        return struct.unpack_from(self.endian + "I", self.blob, at)[0]

    def byte(self, offset, what="byte"):
        at = self._require(offset, 1, what)
        return self.blob[at]

    def pointer(self, offset, what="pointer"):
        """A pointer field of the metadata is an offset from the MetaComponent,
        and 0 is the null pointer."""
        at = self._require(offset, self.pointer_size, what)
        if self.pointer_size == 8:
            (value,) = struct.unpack_from(self.endian + "Q", self.blob, at)
        else:
            (value,) = struct.unpack_from(self.endian + "I", self.blob, at)
        if value == 0:
            return None
        if value >= len(self.blob):
            raise MetadataError("%s: the offset %d is outside of the metadata "
                                "of %d bytes" % (what, value, len(self.blob)))
        return value

    def string(self, offset, what="string"):
        at = self._require(offset, 1, what)
        end = self.blob.find(b"\0", at)
        if end == -1:
            raise MetadataError("%s: the string at %d is not terminated"
                                % (what, offset))
        return self.blob[at:end].decode("utf-8", "replace")

    def string_at_pointer(self, offset, what="string"):
        target = self.pointer(offset, what)
        if target is None:
            return None
        return self.string(target, what)

    def uuid(self, offset, what="uuid"):
        at = self._require(offset, 16, what)
        data = self.blob[at:at + 16]
        d1, d2, d3, d4 = struct.unpack_from(self.endian + "IHHH", data, 0)
        tail = data[12:16]
        return struct.unpack_from(self.endian + "HH", tail, 0)[0], \
            d1, d2, d3, d4, tail

    def field(self, kind, offset, name):
        return offset + self.layouts[kind].fields[name]

    def align_up(self, value):
        alignment = self.pointer_size
        return (value + alignment - 1) // alignment * alignment


class Reader(object):
    """Turn the serialized MetaComponent of a component into plain Python
    objects. Nothing is cached, the whole metadata is walked once."""

    def __init__(self, blob, endian, pointer):
        self.blob = blob
        self.pointer_size = pointer
        self.layouts = struct_layouts(pointer)
        self.cursor = Cursor(blob, 0, endian, pointer, self.layouts)
        self.show_module = False
        self.component = None
        self._interfaces = []
        self._coclasses = []
        self._enumerations = []
        self._types = []

    # -- reading helpers ---------------------------------------------------

    def _pointer_array(self, offset, count, what):
        """A `MetaXxx**` field: `count` offsets, each naming one structure."""
        if offset is None or count == 0:
            return []
        result = []
        for index in range(count):
            result.append(self.cursor.pointer(
                offset + index * self.pointer_size, what))
        return result

    def _int_array(self, offset, count, what):
        if offset is None or count == 0:
            return []
        at = self.cursor._require(offset, count * 4, what)
        return list(struct.unpack_from(self.cursor.endian + "%di" % count,
                                       self.blob, at))

    def _uuid(self, offset, what):
        at = self.cursor._require(offset, 16, what)
        data = self.blob[at:at + 16]
        d1, d2, d3, d4 = struct.unpack_from(self.cursor.endian + "IHHH",
                                            data, 0)
        # mData4 is the two bytes before mData5, and mData5 is printed byte
        # by byte in the order it is stored.
        return "%08x-%04x-%04x-%04x-%s" % (d1, d2, d3, d4,
                                           bytes(data[10:16]).hex())

    # -- the structures ----------------------------------------------------

    def read(self):
        meta = self.cursor
        layout = self.layouts["MetaComponent"]
        if meta.int32(0, "MetaComponent.mMagic") != COMO_MAGIC:
            raise MetadataError("the metadata does not start with the COMO "
                                "magic 0x%x" % COMO_MAGIC)
        size = meta.usize(layout.fields["mSize"], "MetaComponent.mSize")
        if size is not None and size > len(self.blob):
            raise MetadataError("the metadata announces %d bytes but only %d "
                                "are present" % (size, len(self.blob)))

        component = {
            "name": meta.string_at_pointer(layout.fields["mName"]) or "",
            "uri": meta.string_at_pointer(layout.fields["mUri"]) or "",
            "uuid": self._uuid(layout.fields["mUuid"], "MetaComponent.mUuid"),
            "size": size if size is not None else len(self.blob),
            "contract": meta.string_at_pointer(
                layout.fields["mStrContractBlock"]) or "",
        }
        self.component = component

        counts = {}
        for name in ("mNamespaceNumber", "mConstantNumber", "mCoclassNumber",
                     "mEnumerationNumber", "mExternalEnumerationNumber",
                     "mInterfaceNumber", "mExternalInterfaceNumber",
                     "mTypeNumber"):
            counts[name] = meta.int32(layout.fields[name], name)
        component["counts"] = counts

        # The types are filled in first, every other structure names its types
        # through an index into this array.
        types_offset = meta.pointer(layout.fields["mTypes"])
        self._types = [None] * counts["mTypeNumber"]
        for index, address in enumerate(
                self._pointer_array(types_offset, counts["mTypeNumber"],
                                    "MetaComponent.mTypes")):
            self._types[index] = self.read_type(address)

        self._interfaces = [None] * counts["mInterfaceNumber"]
        for index, address in enumerate(self._pointer_array(
                meta.pointer(layout.fields["mInterfaces"]),
                counts["mInterfaceNumber"], "MetaComponent.mInterfaces")):
            self._interfaces[index] = self.read_interface(address)

        self._coclasses = [None] * counts["mCoclassNumber"]
        for index, address in enumerate(self._pointer_array(
                meta.pointer(layout.fields["mCoclasses"]),
                counts["mCoclassNumber"], "MetaComponent.mCoclasses")):
            self._coclasses[index] = self.read_coclass(address)

        self._enumerations = [None] * counts["mEnumerationNumber"]
        for index, address in enumerate(self._pointer_array(
                meta.pointer(layout.fields["mEnumerations"]),
                counts["mEnumerationNumber"], "MetaComponent.mEnumerations")):
            self._enumerations[index] = self.read_enumeration(address)

        component["constants"] = [
            self.read_constant(address) for address in self._pointer_array(
                meta.pointer(layout.fields["mConstants"]),
                counts["mConstantNumber"], "MetaComponent.mConstants")]

        global_namespace = meta.pointer(layout.fields["mGlobalNamespace"])
        if global_namespace is not None:
            root = self.read_namespace(global_namespace)
            component["namespaces"] = [root] if root is not None else []
        else:
            component["namespaces"] = []

        component["interfaces"] = self._interfaces
        component["coclasses"] = self._coclasses
        component["enumerations"] = self._enumerations
        component["types"] = self._types
        # The interfaces and the coclasses are only complete now, so this is
        # the first moment at which a type index can be turned into a name.
        self.resolve_names()
        return component

    def resolve_names(self):
        """Replace every stored type index with the name of that type."""
        for interface in self._interfaces:
            if interface is None:
                continue
            for method in interface["methods"]:
                if method is None:
                    continue
                method["return_type"] = self.render_type(
                    method["return_type_index"], "void")
                for parameter in method["parameters"]:
                    if parameter is not None:
                        parameter["type"] = self.render_type(
                            parameter["type_index"])
            self._resolve_constant_types(interface["constants"])
        for coclass in self._coclasses:
            if coclass is not None:
                self._resolve_constant_types(coclass["constants"])
        self._resolve_constant_types(self.component["constants"])

    def _resolve_constant_types(self, constants):
        for constant in constants:
            if constant is not None:
                constant["type"] = self.render_type(constant["type_index"])

    def read_type(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaType"]
        kind = meta.int32(offset + layout.fields["mKind"], "MetaType.mKind")
        properties = meta.byte(offset + layout.fields["mProperties"])
        index = meta.int32(offset + layout.fields["mIndex"], "MetaType.mIndex")
        external = None
        if properties & TYPE_EXTERNAL:
            trailing = meta.pointer(
                meta.align_up(offset + layout.size()), "MetaType.external")
            if trailing is not None:
                external = meta.string(trailing, "MetaType.external")
        return {"kind": TYPE_KINDS[kind] if 0 <= kind < len(TYPE_KINDS)
                        else "Unknown",
                "kind_index": kind,
                "index": index,
                "properties": properties,
                "external": external}

    def read_constant(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaConstant"]
        value_offset = offset + layout.fields["mValue"]
        at = meta._require(value_offset, 8, "MetaConstant.mValue")
        (raw,) = struct.unpack_from(meta.endian + "Q", self.blob, at)
        (raw_float,) = struct.unpack_from(meta.endian + "d", self.blob, at)
        properties = meta.byte(value_offset + 8,
                               "MetaConstant.mValue.mProperties")
        type_index = meta.int32(offset + layout.fields["mTypeIndex"])
        kind = "Unknown"
        if 0 <= type_index < len(self._types) and self._types[type_index]:
            kind = self._types[type_index]["kind"]
        value = decode_value(kind, raw, raw_float, properties)
        return {"name": meta.string_at_pointer(offset + layout.fields["mName"]),
                "namespace": meta.string_at_pointer(
                    offset + layout.fields["mNamespace"]),
                "type_index": type_index,
                "value": value}

    def read_enumeration(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaEnumeration"]
        count = meta.int32(offset + layout.fields["mEnumeratorNumber"])
        enumerators = []
        for address in self._pointer_array(
                meta.pointer(offset + layout.fields["mEnumerators"]), count,
                "MetaEnumeration.mEnumerators"):
            inner = self.layouts["MetaEnumerator"]
            enumerators.append({
                "name": meta.string_at_pointer(address + inner.fields["mName"]),
                "value": meta.int32(address + inner.fields["mValue"])})
        external = None
        if meta.byte(offset + layout.fields["mProperties"]) & TYPE_EXTERNAL:
            trailing = meta.pointer(
                meta.align_up(offset + layout.size()), "MetaEnumeration.external")
            if trailing is not None:
                external = meta.string(trailing)
        return {"name": meta.string_at_pointer(offset + layout.fields["mName"]),
                "namespace": meta.string_at_pointer(
                    offset + layout.fields["mNamespace"]),
                "external": external,
                "enumerators": enumerators}

    def read_method(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaMethod"]
        count = meta.int32(offset + layout.fields["mParameterNumber"])
        parameters = []
        for address in self._pointer_array(
                meta.pointer(offset + layout.fields["mParameters"]), count,
                "MetaMethod.mParameters"):
            parameters.append(self.read_parameter(address))
        return {"name": meta.string_at_pointer(offset + layout.fields["mName"]),
                "signature": meta.string_at_pointer(
                    offset + layout.fields["mSignature"]),
                "contract": meta.string_at_pointer(
                    offset + layout.fields["mStrContractBlock"]),
                "return_type_index": meta.int32(
                    offset + layout.fields["mReturnTypeIndex"]),
                "deleted": bool(meta.byte(offset + layout.fields["mProperties"])
                                & METHOD_DELETED),
                "parameters": parameters}

    def read_parameter(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaParameter"]
        properties = meta.byte(offset + layout.fields["mProperties"])
        type_index = meta.int32(offset + layout.fields["mTypeIndex"])
        directions = []
        if properties & PARAMETER_IN:
            directions.append("in")
        if properties & PARAMETER_OUT:
            directions.append("out")
        if properties & PARAMETER_CALLEE:
            directions.append("callee")
        default_value = None
        if properties & PARAMETER_VALUE_DEFAULT:
            at = meta.align_up(offset + layout.size())
            default_value = self.read_value(type_index, at)
        return {"name": meta.string_at_pointer(offset + layout.fields["mName"]),
                "type_index": type_index,
                "direction": ", ".join(directions) or "?",
                "has_default": bool(properties & PARAMETER_VALUE_DEFAULT),
                "default": default_value}

    def read_value(self, type_index, offset):
        meta = self.cursor
        at = meta._require(offset, 8, "MetaValue")
        (raw,) = struct.unpack_from(meta.endian + "Q", self.blob, at)
        (raw_float,) = struct.unpack_from(meta.endian + "d", self.blob, at)
        properties = meta.byte(offset + 8, "MetaValue.mProperties")
        kind = "Unknown"
        if 0 <= type_index < len(self._types) and self._types[type_index]:
            kind = self._types[type_index]["kind"]
        return decode_value(kind, raw, raw_float, properties)

    def read_interface(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaInterface"]
        count = meta.int32(offset + layout.fields["mMethodNumber"])
        methods = [self.read_method(address) for address in self._pointer_array(
            meta.pointer(offset + layout.fields["mMethods"]), count,
            "MetaInterface.mMethods")]
        constants = [self.read_constant(address) for address
                     in self._pointer_array(
                         meta.pointer(offset + layout.fields["mConstants"]),
                         meta.int32(offset + layout.fields["mConstantNumber"]),
                         "MetaInterface.mConstants")]
        external = None
        if meta.byte(offset + layout.fields["mProperties"]) & TYPE_EXTERNAL:
            trailing = meta.pointer(
                meta.align_up(offset + layout.size()), "MetaInterface.external")
            if trailing is not None:
                external = meta.string(trailing)
        return {"name": meta.string_at_pointer(offset + layout.fields["mName"]),
                "namespace": meta.string_at_pointer(
                    offset + layout.fields["mNamespace"]),
                "uuid": self._uuid(offset + layout.fields["mUuid"], "MetaInterface.mUuid"),
                "contract": meta.string_at_pointer(
                    offset + layout.fields["mStrContractBlock"]),
                "external": external,
                "base_interface_index": meta.int32(
                    offset + layout.fields["mBaseInterfaceIndex"]),
                "outer_interface_index": meta.int32(
                    offset + layout.fields["mOuterInterfaceIndex"]),
                "nested_interface_indexes": self._int_array(
                    meta.pointer(offset + layout.fields["mNestedInterfaceIndexes"]),
                    meta.int32(offset + layout.fields["mNestedInterfaceNumber"]),
                    "MetaInterface.mNestedInterfaceIndexes"),
                "constants": constants,
                "methods": methods}

    def read_coclass(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaCoclass"]
        constants = [self.read_constant(address) for address
                     in self._pointer_array(
                         meta.pointer(offset + layout.fields["mConstants"]),
                         meta.int32(offset + layout.fields["mConstantNumber"]),
                         "MetaCoclass.mConstants")]
        return {"name": meta.string_at_pointer(offset + layout.fields["mName"]),
                "namespace": meta.string_at_pointer(
                    offset + layout.fields["mNamespace"]),
                "uuid": self._uuid(offset + layout.fields["mUuid"], "MetaInterface.mUuid"),
                "contract": meta.string_at_pointer(
                    offset + layout.fields["mStrContractBlock"]),
                "func_safety_setting": meta.string_at_pointer(
                    offset + layout.fields["mFuncSafetySetting"]),
                "properties": meta.byte(offset + layout.fields["mProperties"]),
                "interface_indexes": self._int_array(
                    meta.pointer(offset + layout.fields["mInterfaceIndexes"]),
                    meta.int32(offset + layout.fields["mInterfaceNumber"]),
                    "MetaCoclass.mInterfaceIndexes"),
                "constants": constants}

    def read_namespace(self, offset):
        if offset is None:
            return None
        meta = self.cursor
        layout = self.layouts["MetaNamespace"]
        entry = {
            "name": meta.string_at_pointer(offset + layout.fields["mName"]),
            "interface_wrapped_index": meta.int32(
                offset + layout.fields["mInterfaceWrappedIndex"]),
            "coclass_indexes": self._int_array(
                meta.pointer(offset + layout.fields["mCoclassIndexes"]),
                meta.int32(offset + layout.fields["mCoclassNumber"]),
                "MetaNamespace.mCoclassIndexes"),
            "interface_indexes": self._int_array(
                meta.pointer(offset + layout.fields["mInterfaceIndexes"]),
                meta.int32(offset + layout.fields["mInterfaceNumber"]),
                "MetaNamespace.mInterfaceIndexes"),
            "enumeration_indexes": self._int_array(
                meta.pointer(offset + layout.fields["mEnumerationIndexes"]),
                meta.int32(offset + layout.fields["mEnumerationNumber"]),
                "MetaNamespace.mEnumerationIndexes"),
            "constant_indexes": self._int_array(
                meta.pointer(offset + layout.fields["mConstantIndexes"]),
                meta.int32(offset + layout.fields["mConstantNumber"]),
                "MetaNamespace.mConstantIndexes"),
            "namespaces": []}
        for address in self._pointer_array(
                meta.pointer(offset + layout.fields["mNamespaces"]),
                meta.int32(offset + layout.fields["mNamespaceNumber"]),
                "MetaNamespace.mNamespaces"):
            child = self.read_namespace(address)
            if child is not None:
                entry["namespaces"].append(child)
        return entry

    # -- rendering ---------------------------------------------------------

    def render_type(self, index, fallback="?"):
        """The name of a type, with its `*` / `&` and, for a type of another
        component, the name of that component.

        A negative index is how a method that returns nothing is written down,
        so the caller says whether `void` or a question mark is the right word
        for it.
        """
        if index is None or index < 0 or index >= len(self._types):
            return fallback
        meta_type = self._types[index]
        if meta_type is None:
            return fallback
        kind = meta_type["kind"]
        if kind == "Array":
            name = "Array<%s>" % self.render_type(meta_type["index"])
        elif kind == "Interface":
            name = self._name_of(self._interfaces, meta_type["index"])
        elif kind == "Coclass":
            name = self._name_of(self._coclasses, meta_type["index"])
        elif kind == "Enum":
            name = self._name_of(self._enumerations, meta_type["index"])
        elif kind == "Triple":
            name = "Triple"
        else:
            name = kind
        if meta_type["properties"] & TYPE_POINTER:
            name += "*"
        if meta_type["properties"] & TYPE_REFERENCE:
            name += "&"
        if meta_type["external"] and (self.show_module
                                      or not meta_type["properties"]
                                      & TYPE_COMO_INSIDE_EXTERNAL):
            name = "%s (%s)" % (name, meta_type["external"])
        return name

    @staticmethod
    def _name_of(entities, index):
        if index is None or index < 0 or index >= len(entities):
            return "?"
        entity = entities[index]
        if entity is None:
            return "?"
        namespace = entity.get("namespace") or ""
        name = entity.get("name") or "?"
        return namespace + "::" + name if namespace else name


def decode_value(kind, raw, raw_float, properties):
    """The MetaValue of a constant, decoded with the TypeKind of the constant.

    The union keeps every value in the same eight bytes, so the kind decides
    which of them is the value, and mProperties carries the radix of an
    integral literal and the floating point specials.
    """
    if properties & VALUE_NAN:
        return "NaN"
    if properties & VALUE_POSITIVE_INFINITY:
        return "Infinity"
    if properties & VALUE_NEGATIVE_INFINITY:
        return "-Infinity"
    if kind == "Boolean":
        return bool(raw & 0xFF)
    if kind in ("Char", "Byte", "Short", "Integer", "Long"):
        value = raw
        if kind == "Char":
            value = raw & 0xFF
        elif kind == "Byte":
            value = raw & 0xFF
        elif kind == "Short":
            value = struct.unpack("<h", struct.pack("<H", raw & 0xFFFF))[0]
        elif kind == "Integer":
            value = struct.unpack("<i", struct.pack("<I", raw & 0xFFFFFFFF))[0]
        else:
            value = struct.unpack("<q", struct.pack("<Q", raw))[0]
            if value < 0:
                value = struct.unpack("<q", struct.pack("<Q", raw))[0]
        radix = properties & VALUE_RADIX_MASK
        if radix == 16:
            return "0x%x" % (value & (2 ** 64 - 1))
        if radix == 8:
            return "0%o" % (value & (2 ** 64 - 1))
        if radix == 2:
            return "0b%s" % bin(value & (2 ** 64 - 1))[2:]
        return value
    if kind in ("Float", "Double"):
        return raw_float
    return raw


# ---------------------------------------------------------------------------
# Model
# ---------------------------------------------------------------------------

class Component(object):
    """The read metadata, plus the views the renderers need: the full name of
    an entity, the interfaces a coclass implements, the signature of a
    method."""

    def __init__(self, document, path):
        self.document = document
        self.path = path
        self.name = document["name"]
        self.interfaces = document["interfaces"]
        self.coclasses = document["coclasses"]
        self.enumerations = document["enumerations"]
        self.constants = document["constants"]
        self._by_name = {}
        for index, interface in enumerate(self.interfaces):
            if interface:
                self._by_name.setdefault(self.full_name(interface),
                                         ("interface", index))
        for index, coclass in enumerate(self.coclasses):
            if coclass:
                self._by_name.setdefault(self.full_name(coclass),
                                         ("coclass", index))
        # The names are remembered before anything is filtered out, so that a
        # base interface or an implemented interface is still named when the
        # entity it points at is not part of the dump.
        self.interface_names = [self.full_name(i) if i else "?"
                                for i in self.interfaces]
        self.coclass_names = [self.full_name(c) if c else "?"
                              for c in self.coclasses]

    @staticmethod
    def full_name(entity):
        if entity is None:
            return "?"
        namespace = entity.get("namespace") or ""
        name = entity.get("name") or "?"
        return namespace + "::" + name if namespace else name

    def base_interface(self, interface):
        index = interface["base_interface_index"]
        if index is not None and 0 <= index < len(self.interface_names):
            return self.interface_names[index]
        return ""

    def coclass_interfaces(self, coclass):
        return [self.interface_names[index]
                for index in coclass["interface_indexes"]
                if 0 <= index < len(self.interface_names)]

    def signature(self, method, with_contract=False):
        parameters = ", ".join(
            "[%s] %s %s" % (parameter["direction"], parameter["type"],
                            parameter["name"] or "")
            for parameter in method["parameters"])
        text = "%s %s(%s)" % (method["return_type"], method["name"],
                              parameters)
        if with_contract and method.get("contract"):
            text = "%s //@%s" % (text, method["contract"])
        return text

    def namespaces(self):
        """(name, coclasses, interfaces, enumerations) for every namespace.

        The name of a MetaNamespace is the whole path - `como::util::regex` -
        and not only the last part of it, so it is taken as it is. The name of
        the global namespace is `__global__`, which means no namespace at all.
        """
        result = []

        def walk(namespace):
            name = namespace["name"] or ""
            if name == "__global__":
                name = ""
            # A filtered out entity is a None in the array, and a namespace
            # that holds nothing but those is left out entirely.
            result.append((name,
                           [self.coclasses[i] for i in namespace["coclass_indexes"]
                            if 0 <= i < len(self.coclasses)
                            and self.coclasses[i] is not None],
                           [self.interfaces[i] for i in namespace["interface_indexes"]
                            if 0 <= i < len(self.interfaces)
                            and self.interfaces[i] is not None],
                           [self.enumerations[i] for i in namespace["enumeration_indexes"]
                            if 0 <= i < len(self.enumerations)
                            and self.enumerations[i] is not None]))
            for child in namespace["namespaces"]:
                walk(child)
        for namespace in self.document["namespaces"]:
            walk(namespace)
        return result

    def stats(self):
        """The numbers of the component, or of what is left of it after it
        has been filtered."""
        coclasses = [c for c in self.coclasses if c]
        interfaces = [i for i in self.interfaces if i]
        methods = sum(len(interface["methods"]) for interface in interfaces)
        constants = sum(len(interface["constants"]) for interface in interfaces)
        constants += sum(len(coclass["constants"]) for coclass in coclasses)
        return {"coclasses": len(coclasses),
                "interfaces": len(interfaces),
                "enumerations": len([e for e in self.enumerations if e]),
                "namespaces": len([entry for entry in self.namespaces()
                                   if entry[1] or entry[2] or entry[3]]),
                "methods": methods,
                "constants": constants,
                "types": len(self.document["types"])}


# ---------------------------------------------------------------------------
# Loading
# ---------------------------------------------------------------------------

def load(path, raw=False, show_module=False):
    """Read the metadata of one component.

    `raw` is for the file written by `cdlc -save-metadata`, which holds the
    serialized MetaComponent without the ELF around it.
    """
    fd = open(path, "rb")
    try:
        data = fd.read()
    finally:
        fd.close()

    if raw:
        endian = "<"
        pointer = 8
        blob = data[pointer:]
    else:
        elf = Elf(data)
        endian = elf.endian
        pointer = 8 if elf.bits == 64 else 4
        section = elf.section(".metadata")
        if section is None:
            raise MetadataError("%s carries no .metadata section" % path)
        if len(section) <= pointer:
            raise MetadataError("the .metadata section of %s is too small"
                                % path)
        # The section holds `struct __MetadataWrapper__`: the size of the
        # metadata and then the MetaComponent itself.
        blob = section[pointer:]
    reader = Reader(blob, endian, pointer)
    reader.show_module = show_module
    return Component(reader.read(), path)


# ---------------------------------------------------------------------------
# Renderers
# ---------------------------------------------------------------------------

def render_json(component, compact=False):
    document = {
        "component": component.name,
        "path": component.path,
        "uuid": component.document["uuid"],
        "uri": component.document["uri"],
        "stats": component.stats(),
        "constants": component.constants,
        "coclasses": [dict(coclass,
                           full_name=component.full_name(coclass),
                           interfaces=component.coclass_interfaces(coclass))
                      for coclass in component.coclasses if coclass],
        "enumerations": [dict(enumeration,
                              full_name=component.full_name(enumeration))
                         for enumeration in component.enumerations
                         if enumeration],
        "interfaces": [dict(interface,
                            full_name=component.full_name(interface),
                            base=component.base_interface(interface))
                       for interface in component.interfaces if interface],
        "namespaces": [{"name": name,
                        "coclasses": [component.full_name(c) for c in coclasses],
                        "interfaces": [component.full_name(i) for i in interfaces],
                        "enumerations": [component.full_name(e)
                                         for e in enumerations]}
                       for name, coclasses, interfaces, enumerations
                       in component.namespaces()],
    }
    if compact:
        return json.dumps(document, separators=(",", ":"), sort_keys=False,
                          ensure_ascii=False)
    return json.dumps(document, indent=2, sort_keys=False, ensure_ascii=False)


def render_markdown(component):
    lines = []
    add = lines.append
    stats = component.stats()
    add("# COMO component `%s`" % component.name)
    add("")
    add("<!-- generated by tools/metadata_dump.py, do not edit by hand -->")
    add("")
    add("| item | value |")
    add("| --- | --- |")
    add("| file | `%s` |" % component.path)
    add("| uuid | `%s` |" % component.document["uuid"])
    add("| uri | %s |" % component.document["uri"])
    for key in ("namespaces", "coclasses", "interfaces", "enumerations",
                "methods", "constants"):
        add("| %s | %d |" % (key, stats[key]))
    add("")

    for name, coclasses, interfaces, enumerations in component.namespaces():
        if not (coclasses or interfaces or enumerations):
            continue
        add("## namespace %s" % (name or "(global)"))
        add("")
        for coclass in coclasses:
            if coclass is None:
                continue
            add("### coclass `%s`" % component.full_name(coclass))
            add("")
            add("- uuid: `%s`" % coclass["uuid"])
            implemented = component.coclass_interfaces(coclass)
            if implemented:
                add("- implements: %s" % ", ".join("`%s`" % i
                                                   for i in implemented))
            for constant in coclass["constants"]:
                add("- const `%s %s = %s`" % (constant["type"],
                                              constant["name"],
                                              constant["value"]))
            add("")
        for interface in interfaces:
            if interface is None:
                continue
            add("### interface `%s`" % component.full_name(interface))
            add("")
            add("- uuid: `%s`" % interface["uuid"])
            if component.base_interface(interface):
                add("- extends: `%s`" % component.base_interface(interface))
            if interface["constants"]:
                add("- constants: %s" % ", ".join(
                    "`%s = %s`" % (c["name"], c["value"])
                    for c in interface["constants"]))
            if interface["methods"]:
                add("")
                add("```")
                for method in interface["methods"]:
                    if method is None:
                        continue
                    add("    %s;" % component.signature(method))
                add("```")
            add("")
        for enumeration in enumerations:
            if enumeration is None:
                continue
            add("### enum `%s`" % component.full_name(enumeration))
            add("")
            add("```")
            add("    %s" % ", ".join("%s = %d" % (e["name"], e["value"])
                                     for e in enumeration["enumerators"]))
            add("```")
            add("")
    return "\n".join(lines)


def render_cdl(component):
    """A CCDL like reconstruction: the declarations as a caller would write
    them, which is the shape an AI assistant can reason about."""
    lines = []
    add = lines.append
    add("// component %s" % component.name)
    add("// uri %s" % component.document["uri"])
    add("// uuid %s" % component.document["uuid"])
    add("")
    for name, coclasses, interfaces, enumerations in component.namespaces():
        if not (coclasses or interfaces or enumerations):
            continue
        # The global namespace has no name, and its declarations are written
        # without a namespace around them.
        pad = "    " if name else ""
        if name:
            add("namespace %s {" % name)
            add("")
        for enumeration in enumerations:
            if enumeration is None:
                continue
            add("%senum %s {" % (pad, enumeration["name"]))
            for enumerator in enumeration["enumerators"]:
                add("%s    %s = %d," % (pad, enumerator["name"],
                                        enumerator["value"]))
            add("%s}" % pad)
            add("")
        for interface in interfaces:
            if interface is None:
                continue
            base = component.base_interface(interface)
            add("%sinterface %s%s {" % (pad, interface["name"],
                                        " : " + base if base else ""))
            for constant in interface["constants"]:
                add("%s    const %s %s = %s;" % (pad, constant["type"],
                                                 constant["name"],
                                                 constant["value"]))
            for method in interface["methods"]:
                if method is None:
                    continue
                add("%s    %s%s;" % (pad, "// deleted " if method["deleted"]
                                     else "", component.signature(method)))
            add("%s}" % pad)
            add("")
        for coclass in coclasses:
            if coclass is None:
                continue
            add("%scoclass %s {" % (pad, coclass["name"]))
            implemented = component.coclass_interfaces(coclass)
            if implemented:
                add("%s    // implements %s" % (pad, ", ".join(implemented)))
            for constant in coclass["constants"]:
                add("%s    const %s %s = %s;" % (pad, constant["type"],
                                                 constant["name"],
                                                 constant["value"]))
            add("%s}" % pad)
            add("")
        if name:
            add("}")
            add("")
    return "\n".join(lines)


def render_text(component):
    lines = []
    add = lines.append
    add("component %s" % component.name)
    add("    uri          %s" % component.document["uri"])
    add("    uuid         %s" % component.document["uuid"])
    add("    size         %d" % component.document["size"])
    counts = component.document["counts"]
    add("    namespaces   %d" % counts["mNamespaceNumber"])
    add("    coclasses    %d" % counts["mCoclassNumber"])
    add("    interfaces   %d (+%d external)" % (counts["mInterfaceNumber"],
                                                counts["mExternalInterfaceNumber"]))
    add("    enumerations %d (+%d external)" % (counts["mEnumerationNumber"],
                                                counts["mExternalEnumerationNumber"]))
    add("    types        %d" % counts["mTypeNumber"])
    add("")

    def walk(namespace, depth):
        pad = "    " * depth
        name = namespace["name"] or ""
        if name == "__global__":
            name = ""
        add("%snamespace %s" % (pad, name or "(global)"))
        for index in namespace["coclass_indexes"]:
            if 0 <= index < len(component.coclasses):
                coclass = component.coclasses[index]
                if coclass is None:
                    continue
                add("%s    coclass %s" % (pad, coclass["name"]))
                add("%s        uuid %s" % (pad, coclass["uuid"]))
                for implemented in component.coclass_interfaces(coclass):
                    add("%s        implements %s" % (pad, implemented))
        for index in namespace["interface_indexes"]:
            if 0 <= index < len(component.interfaces):
                interface = component.interfaces[index]
                if interface is None:
                    continue
                add("%s    interface %s" % (pad, interface["name"]))
                add("%s        uuid %s" % (pad, interface["uuid"]))
                if component.base_interface(interface):
                    add("%s        extends %s" % (pad,
                                                  component.base_interface(interface)))
                for method in interface["methods"]:
                    if method is None:
                        continue
                    add("%s        %s;" % (pad, component.signature(method)))
        for index in namespace["enumeration_indexes"]:
            if 0 <= index < len(component.enumerations):
                enumeration = component.enumerations[index]
                if enumeration is None:
                    continue
                add("%s    enum %s" % (pad, enumeration["name"]))
                add("%s        %s" % (pad, ", ".join(
                    "%s=%d" % (e["name"], e["value"])
                    for e in enumeration["enumerators"])))
        for child in namespace["namespaces"]:
            walk(child, depth + 1)

    for namespace in component.document["namespaces"]:
        walk(namespace, 1)
    return "\n".join(lines)


def render_names(component):
    lines = []
    for coclass in component.coclasses:
        if coclass:
            lines.append("coclass %s" % component.full_name(coclass))
    for interface in component.interfaces:
        if interface:
            lines.append("interface %s" % component.full_name(interface))
    for enumeration in component.enumerations:
        if enumeration:
            lines.append("enum %s" % component.full_name(enumeration))
    return "\n".join(lines)


RENDERERS = {
    "json": render_json,
    "md": render_markdown,
    "cdl": render_cdl,
    "text": render_text,
    "names": render_names,
}


# ---------------------------------------------------------------------------
# Filtering
# ---------------------------------------------------------------------------

def keep(entity, component, wanted_namespaces, wanted_kind, wanted_names,
         pattern):
    if entity is None:
        return False
    namespace = entity.get("namespace") or ""
    name = entity.get("name") or ""
    if wanted_namespaces:
        if not any(namespace == item or namespace.startswith(item + "::")
                   for item in wanted_namespaces):
            return False
    if wanted_names:
        if name not in wanted_names and component.full_name(entity) \
                not in wanted_names:
            return False
    if pattern is not None and not pattern.search(
            component.full_name(entity)):
        return False
    return True


def apply_filter(component, args):
    """Drop the entities the caller did not ask for, in place, so that the
    renderers see only what is kept."""
    # `como.text` and `como::text` are the same namespace, accept both.
    namespaces = set((item or "").replace(".", "::")
                     for item in (args.namespace or []))
    kind = args.only

    def flatten(values):
        """`--coclass A --coclass B` and `--coclass A,B` are the same two
        names; a comma separated list keeps a long list on one line."""
        return set(name.strip()
                   for value in (values or [])
                   for name in value.split(",")
                   if name.strip())

    names = set()
    if kind in ("", "coclass"):
        names |= flatten(args.coclass)
    if kind in ("", "interface"):
        names |= flatten(args.interface)
    pattern = re.compile(args.grep) if args.grep else None

    def wanted(entity, entity_kind):
        if kind and kind != entity_kind:
            return False
        return keep(entity, component, namespaces, kind, names, pattern)

    component.coclasses = [c if (c and wanted(c, "coclass")) else None
                           for c in component.coclasses]
    component.interfaces = [i if (i and wanted(i, "interface")) else None
                            for i in component.interfaces]
    component.enumerations = [e if (e and wanted(e, "enum")) else None
                              for e in component.enumerations]
    if namespaces or names or pattern or kind:
        component.constants = []


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

def default_component():
    """The libcore.so of the current build, whether the tool is called from
    the root of the repository or from tools/."""
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    candidate = os.path.join(root, DEFAULT_COMPONENT)
    if os.path.isfile(candidate):
        return candidate
    if os.path.isfile(DEFAULT_COMPONENT):
        return DEFAULT_COMPONENT
    return candidate


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Dump the COMO metadata of a component (.so).")
    parser.add_argument("files", nargs="*", metavar="FILE",
                        help="the components (.so) to read, any number of "
                             "them; without one %s of the current build is "
                             "read" % DEFAULT_COMPONENT)
    parser.add_argument("--format", default="json", choices=sorted(RENDERERS),
                        help="how to render the metadata (default: json)")
    parser.add_argument("--out", default="",
                        help="write the dump into this file instead of "
                             "printing it")
    parser.add_argument("--namespace", action="append",
                        help="keep only this namespace and its children, "
                             "may be given more than once")
    parser.add_argument("--coclass", action="append", metavar="NAME",
                        help="keep only this coclass; the option may be "
                             "repeated and the names may be given as a "
                             "comma separated list")
    parser.add_argument("--interface", action="append", metavar="NAME",
                        help="keep only this interface; the option may be "
                             "repeated and the names may be given as a "
                             "comma separated list")
    parser.add_argument("--only", default="",
                        choices=["", "coclass", "interface", "enum"],
                        help="keep only this kind of entity")
    parser.add_argument("--grep", default="",
                        help="keep the entities whose full name matches this "
                             "regular expression")
    parser.add_argument("--show-module", action="store_true",
                        help="name the module of an external type; the types "
                             "of the COMO runtime itself are not named by "
                             "default")
    parser.add_argument("--compact", action="store_true",
                        help="write the JSON without indentation")
    parser.add_argument("--raw", action="store_true",
                        help="the files are metadata saved by "
                             "`cdlc -save-metadata`, not ELF components")
    parser.add_argument("--stats", action="store_true",
                        help="print only the numbers of the component")
    parser.add_argument("--check", action="store_true",
                        help="only check that the metadata can be read, and "
                             "report the component it belongs to")
    parser.add_argument("--quiet", action="store_true",
                        help="print nothing but the errors")
    args = parser.parse_args(argv)

    files = args.files or [default_component()]
    rendered = []
    for path in files:
        if not os.path.isfile(path):
            sys.stderr.write("error: %s does not exist.\n" % path)
            if not args.files:
                sys.stderr.write("       nothing was named on the command "
                                 "line, so the default %s was tried.\n"
                                 % default_component())
            return 1
        try:
            component = load(path, raw=args.raw,
                             show_module=args.show_module)
        except MetadataError as error:
            sys.stderr.write("error: %s: %s\n" % (path, error))
            return 1

        if args.check:
            print("%s: ok, %s" % (path, ", ".join(
                "%d %s" % (value, key)
                for key, value in component.stats().items())))
            continue

        if args.stats:
            rendered.append("%s: %s" % (component.name, ", ".join(
                "%s=%d" % (key, value)
                for key, value in component.stats().items())))
            continue

        apply_filter(component, args)
        if args.format == "json":
            rendered.append(render_json(component, compact=args.compact))
        else:
            rendered.append(RENDERERS[args.format](component))

    text = "\n".join(rendered)
    if args.out:
        directory = os.path.dirname(os.path.abspath(args.out))
        if directory and not os.path.isdir(directory):
            os.makedirs(directory)
        fd = open(args.out, "w", encoding="utf-8")
        try:
            fd.write(text)
            if not text.endswith("\n"):
                fd.write("\n")
        finally:
            fd.close()
        if not args.quiet:
            print("written: %s" % args.out)
    elif text and not args.quiet:
        print(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
