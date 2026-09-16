# metadata_dump.py — dumping the metadata of a COMO component

`tools/metadata_dump.py` reads the metadata carried by a COMO component
(`.so`) and renders it as text that humans and AI can both use directly.

```bash
python3 tools/metadata_dump.py [FILE ...] [options]
```

## Why this tool

`cdlc -ComoMetadataReader <file.so>` prints the same metadata, but it has
three drawbacks:

- it needs a `cdlc` binary of the **same architecture** as the component, so a
  cross built component cannot be read on another host;
- its output is a field by field transcription of the C structures — pointers,
  indexes and enumerations all have to be translated by hand;
- it has no filtering, several hundred interfaces come out in one blob that
  does not fit into a prompt.

This tool uses nothing but the Python standard library and reads the **ELF file
directly**, so it is architecture independent, and it renders the metadata the
way a caller of the component needs it: resolved type names, method signatures
with the `[in]`/`[out]`/`[callee]` direction of every parameter, and the
implements/extends relations between coclasses and interfaces.

## Input files

The component file names are **positional arguments**, and any number of them
may be given:

```bash
python3 tools/metadata_dump.py bin/target/como.linux.x64.rls/HelloWorld_demo.so
python3 tools/metadata_dump.py comort.so libcore.so --check
```

Only when no file is named does the tool fall back to the default
`bin/target/como.linux.x64.rls/libcore.so`, which it locates from its own path,
so it works from the root of the repository and from `tools/` alike. If the
file cannot be found it is an error, and the message says that the default was
the one being tried.

With several components the dumps are concatenated in order; `--check` and
`--stats` prefix every line with the file name or the component name.

`--raw` reads the metadata files saved separately by `cdlc -save-metadata`
instead of an ELF component.

## Output formats `--format`

| format | what it is for |
| --- | --- |
| `json` | the complete model, machine readable, **the default** |
| `md` | markdown: overview, one section per namespace, signatures |
| `cdl` | a CCDL like reconstruction of the declarations |
| `text` | an indented tree, close to `cdlc -ComoMetadataReader` |
| `names` | only the names, one per line, for grep and as an index for AI |

`--compact` writes the JSON without indentation, `--out <file>` writes into a
file (the directory is created if needed), and `--quiet` prints nothing but
the errors.

### `names`

```console
$ python3 tools/metadata_dump.py --format names bin/target/como.linux.x64.rls/HelloWorld_demo.so
coclass como::demo::CFoo
interface como::IInterface
interface como::demo::IFoo
interface como::IClassObject
interface como::IMetaComponent
```

### `text`

```console
$ python3 tools/metadata_dump.py --format text bin/target/como.linux.x64.rls/HelloWorld_demo.so
component Foo
    uri          http://como.org/component/sample/HelloWorld_demo.so
    uuid         1cc653f2-fcf8-b794-50b9-cc6518f76945
    size         5418
    namespaces   1
    coclasses    1
    interfaces   4 (+3 external)
    enumerations 0 (+0 external)
    types        14

    namespace (global)
        namespace como
            interface IInterface
                uuid 00000000-0000-0000-0000-000000000000
                como::IInterface* Probe([in] InterfaceID iid);
                Integer AddRef([in] HANDLE id);
                ...
```

### `cdl`

```console
$ python3 tools/metadata_dump.py --format cdl --coclass CFoo bin/target/como.linux.x64.rls/HelloWorld_demo.so

// component Foo
// uri http://como.org/component/sample/HelloWorld_demo.so
// uuid 1cc653f2-fcf8-b794-50b9-cc6518f76945

namespace como::demo {

    coclass CFoo {
        // implements como::demo::IFoo, como::IClassObject
    }

}
```

### `json`

```console
$ python3 tools/metadata_dump.py --format json --coclass CFoo bin/target/como.linux.x64.rls/HelloWorld_demo.so
{
  "component": "Foo",
  "path": "bin/target/como.linux.x64.rls/HelloWorld_demo.so",
  "uuid": "1cc653f2-fcf8-b794-50b9-cc6518f76945",
  "uri": "http://como.org/component/sample/HelloWorld_demo.so",
  "stats": { "coclasses": 1, "interfaces": 0, ... },
  "constants": [],
  "coclasses": [
    {
      "name": "CFoo",
      "namespace": "como::demo",
      "uuid": "2406ffba-6829-cd0b-e83b-ff9869130f1c",
      "full_name": "como::demo::CFoo",
      "interfaces": [ "como::demo::IFoo", "como::IClassObject" ],
      "interface_indexes": [ 1, 2 ],
      ...
    }
  ],
  "enumerations": [],
  "interfaces": []
}
```

## Only the numbers

```console
$ python3 tools/metadata_dump.py --check bin/target/como.linux.x64.rls/HelloWorld_demo.so
bin/target/como.linux.x64.rls/HelloWorld_demo.so: ok, 1 coclasses, 4 interfaces, 0 enumerations, 2 namespaces, 33 methods, 0 constants, 14 types

$ python3 tools/metadata_dump.py --stats
libcore: coclasses=138, interfaces=390, enumerations=7, namespaces=26, methods=3086, constants=259, types=852
```

`--check` only verifies that the metadata can be read and reports which
component it belongs to, which makes it a handy smoke test in a script;
`--stats` prints nothing but the numbers.

## Filtering

libcore carries several hundred interfaces, and a dump that does not fit into
a prompt is a dump nobody reads. The filters are applied **before** rendering:

| option | meaning |
| --- | --- |
| `--namespace NS` | keep only this namespace and its children, may be repeated; `como.text` and `como::text` are the same |
| `--coclass NAME` | keep only this coclass, may be repeated or comma separated |
| `--interface NAME` | keep only this interface, may be repeated or comma separated |
| `--only {coclass,interface,enum}` | keep only this kind of entity |
| `--grep REGEX` | keep the entities whose full name matches this regular expression |

A name may be a short name (`CFieldPosition`) or a full name
(`como::text::CFieldPosition`). As soon as any filter is in effect the constant
table is dropped, because a constant cannot be attributed to a single entity.

```bash
python3 tools/metadata_dump.py --format cdl --namespace como.text
python3 tools/metadata_dump.py --coclass CFieldPosition,CParsePosition
python3 tools/metadata_dump.py --format md --grep '.*Decimal.*'
```

Note that `--coclass` and `--interface` take exactly **one** value, so several
names need commas or a repeated option:

```bash
--coclass CFieldPosition,CParsePosition                 # right
--interface IParsePosition --interface IFieldPosition   # right
--coclass CFieldPosition CParsePosition                 # wrong: the second
                                                        # name becomes a file
```

## Common invocations

```bash
# can this component be read, and which one is it
python3 tools/metadata_dump.py --check HelloWorld_demo.so

# an index of "what is in this component", for AI
python3 tools/metadata_dump.py --format names libcore.so

# the complete signatures of one class, for AI
python3 tools/metadata_dump.py --format cdl --coclass CDecimalFormat libcore.so

# one package only
python3 tools/metadata_dump.py --format md --namespace como.text

# regenerate the API documentation of the whole libcore
python3 tools/metadata_dump.py --format md --out docs/libcore_api.md
```

`docs/libcore_api.md` is produced by that last command; its header says
`<!-- generated by tools/metadata_dump.py, do not edit by hand -->`, so running
the command again is how it is updated.

## Where the metadata comes from

`cdlc` compiles the `.cdl` files into a `como::MetaComponent` and writes it
into the `.metadata` section, wrapped in

```c
struct __MetadataWrapper__ {
    size_t          mSize;      // the size of mMetadata
    unsigned char   mMetadata[mSize];
};
```

Every pointer of every `MetaXxx` structure inside `mMetadata` is stored as an
offset relative to the first byte of `MetaComponent` — that is what
`MetadataSerializer::SerializeAdjust()` does — so the whole metadata is
position independent and can be read without loading the component.

The ELF reader built into the tool goes only as far as finding a section by
name and handles both classes and both byte orders, so a cross built component
reads just as well on the development host. It needs no `cdlc`, no
`libcore.so`, and the component does not have to be loadable with `dlopen`.

## Exit status

| code | meaning |
| --- | --- |
| 0 | success |
| 1 | the file does not exist, is not an ELF file, has no `.metadata` section, or its metadata is damaged |

The error message is of the form `error: <file>: <reason>`.
