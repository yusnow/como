# The interface based security mechanism

This note is about the `como::security` family of interfaces: **whether an operation is allowed is carried by an interface, not by a global switch**. It is the counterpart of Java's `java.security.Guard` / `Permission` / `PermissionCollection` / `Permissions` / `SecurityManager`.

One sentence: **whoever is about to touch something asks that thing's guard (`IGuard`) first; what the guard holds is a permission (`IPermission`); a number of permissions are gathered in a permission collection (`IPermissionCollection`), and the collection answers whether those permissions together are enough.**

## 1. Roles and files

| Role | COMO interface | Contract file | Java |
| --- | --- | --- | --- |
| Guard | `IGuard` | `libcore/cdl/como/security/IGuard.cdl` | `java.security.Guard` |
| Permission | `IPermission` | `libcore/cdl/como/security/IPermission.cdl` | `java.security.Permission` |
| Permission collection | `IPermissionCollection` | `libcore/cdl/como/security/IPermissionCollection.cdl` | `java.security.PermissionCollection` |
| Mixed collection | `CPermissions` (serves `IPermissionCollection`) | `libcore/cdl/como/security.cdl` | `java.security.Permissions` |
| Basic permission (a name alone) | `CRuntimePermission` | `libcore/cdl/como/core3.cdl` | `java.lang.RuntimePermission` |
| Property permission (a name plus actions) | `CPropertyPermission` | `libcore/cdl/como/util.cdl` | `java.util.PropertyPermission` |
| Security manager | `ISecurityManager` | `libcore/cdl/como/core/ISecurityManager.cdl` | `java.lang.SecurityManager` |

How they fit together:

```
caller ── about to touch something ──> IGuard::CheckGuard(object)
                                          │  (E_SECURITY_EXCEPTION when not allowed)
                                          └─ ISecurityManager::CheckPermission(perm)
                                                  │
                                                  └─ IPermissionCollection::Implies(perm)
                                                          │
                                                          └─ IPermission::Implies(perm), one by one
```

The C++ side is three layers; the interfaces are in CDL, the classes are in `libcore/inc/como/security/` (the two concrete permissions live in `libcore/inc/como/core/` and `libcore/inc/como/util/`):

- `Permission`: `IPermission` + `IGuard` + `ISerializable`, holds the name; `CheckGuard` does nothing (Java does nothing there when no manager is installed).
- `BasicPermission : Permission`: the name alone, `GetActions()` answers the empty text, `Implies()` decides by name (wildcards included).
- `CPropertyPermission : BasicPermission`: besides the name it holds the two action bits `read` / `write`, `GetActions()` answers the canonical text, and `Implies()` asks the actions as well.
- `PermissionCollection`: the read-only flag; `Permissions : PermissionCollection`: holds permissions, OR-wise `Implies`, snapshot enumeration.

What a client asks any of them by is an id made out of the name, not a number written down anywhere; section 9 tells how, and how a test pins the names against the generated constants.

## 2. The five methods of `IPermission`

| Method | Contract | How this tree answers |
| --- | --- | --- |
| `CheckGuard(object)` | whether `object` may be touched, `E_SECURITY_EXCEPTION` when not | no security manager is in force, so always `NOERROR` (the same as Java with no `SecurityManager` installed) |
| `GetName(name)` | the name given at the construction, always `NOERROR` | the name is kept by `Permission::Constructor` |
| `GetActions(actions)` | the actions this permission stands for, always `NOERROR` | a basic permission answers the empty text; a property permission answers `read` / `write` / `read,write` |
| `Implies(permission, result)` | whether this one already covers that one, always `NOERROR` | the kind (coclass name) first, then the name; a property permission also compares the action bits |
| `NewPermissionCollection(collection)` | a collection fit for permissions of this kind | always a new `CPermissions` (Java's `BasicPermission` / `PropertyPermission` also answer a collection each; Java's base `Permission` answers null, this tree answers the general collection there) |

### The name rules of `Implies` (row for row what Java's `BasicPermission` answers)

Let this one be named `M` and the other one `T`:

1. `M` and `T` are the same text: true;
2. `M` is `*`: true (it covers names without any dot as well);
3. `M` ends with `.*` and `T` starts with what is left of `M` once the trailing `*` is taken off: true (`a.*` covers `a.b` and `a.b.c`, and **not** `a` itself);
4. everything else: false; a `permission` that is not there at all is covered by nothing.

### The action rules of `Implies` (property permissions)

Once the name has passed, `(my action bits & its action bits) == its action bits` is required, the same as Java's `PropertyPermission.implies`. So:

- `a/read` does not cover `a/write`, and `a/write` does not cover `a/read`;
- `a/read,write` covers both `a/read` and `a/write`;
- `a/read` does **not** cover `a/read,write`.

### The kind is part of the identity

`BasicPermission::Implies` compares kinds through `Object::GetCoclassName`: `CRuntimePermission("a")` and `CPropertyPermission("a", "read")` do not cover one another, and `CRuntimePermission("*")` does not reach into another kind. That is the same thing as Java's `p.getClass() != getClass()`.

## 3. The permission collection `IPermissionCollection`

| Method | Contract | How this tree answers |
| --- | --- | --- |
| `Add(permission)` | put it in; refuse once read-only; refuse nothing at all | read-only answers `E_UNSUPPORTED_OPERATION_EXCEPTION`, nothing answers `E_NULL_POINTER_EXCEPTION` |
| `Implies(permission, result)` | covered when any one of them covers it | asked one by one, stopping at the first true; an empty collection answers false |
| `GetElements(elements)` | hand out every permission in it | hands out a **snapshot**; walking it does not touch the collection |
| `IsReadOnly(readonly)` | whether it is read-only | false until `SetReadOnly()` |
| `SetReadOnly()` | takes nothing new from then on | sets the flag, may be called again |

`CPermissions` is the kind that takes permissions of any kind (Java's `Permissions`), so `CRuntimePermission` and `CPropertyPermission` may stand in one collection and each still answers by its own rules.

## 4. Where the checks happen, and why everything is let through today

The real call sites are written the way Java has them; only **the end that starts the check** is not in place yet:

- `Locale::SetDefault` (`libcore/src/como/util/Locale.cpp`) builds `CPropertyPermission("user.language", "write")` before changing the default locale and hands it to `ISecurityManager::CheckPermission`;
- `TimeZone::SetDefault` (`libcore/src/como/util/TimeZone.cpp`) checks the `write` of `user.timeZone` the same way;
- three methods of `File` check `CRuntimePermission("getFileSystemAttributes")`;
- `System::GetProperty` goes through the name based `ISecurityManager::CheckPropertyAccess(key)` instead, with no permission object.

But `System::GetSecurityManager()` answers nothing (`libcore/src/como/core/System.cpp` returns `nullptr` outright, and `ISecurityManager` has no coclass yet), so none of those branches is ever entered. **The interfaces are in place and the policy is not**: add a coclass of `ISecurityManager` and let `System::GetSecurityManager()` hand it out, and those checks take effect at once, with no caller changed.

`IGuard::CheckGuard` sits in the same position: what it should do is `checkPermission(this)` when a manager is in force, and with none it answers `NOERROR`.

## 5. The tests of this family

| Directory | Target | Point of view | Cases |
| --- | --- | --- | --- |
| `test/libcore/como/security/permission` | `testPermission` | `IPermission`: name, actions, `Implies`, `CheckGuard`, `NewPermissionCollection`, the add/ask/read of `IPermissionCollection`, and the ids the names make | 15 |
| `test/libcore/como/security/permissions` | `testPermissions` | `CPermissions` as a collection: read-only, holding, OR-wise `Implies`, enumeration, refusal once read-only | 4 |
| `test/libcore/como/core/runtimepermission` | `testRuntimePermission` | `CRuntimePermission` as a coclass: registration, metadata, the name round trip | 5 |

Every expected row in `testPermission` comes from a JDK probe (`java.lang.RuntimePermission`, `java.util.PropertyPermission`, `java.security.Permissions`), not from reading the implementation. The table driven cases use `EXPECT`: one wrong row must not hide the rows after it.

How to run them:

```bash
source build/envsetup.sh
como_linux_x64
cd $OUT_PATH && cmake . && make -j16 testPermission testPermissions
export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
$BIN_PATH/testPermission
$BIN_PATH/testPermissions
```

After a source change under `libcore`, the library has to be built and refreshed under `bin` before the tests see it:

```bash
cd $OUT_PATH && make -j16 libcore
cp $OUT_PATH/libcore/src/libcore.so $BIN_PATH/libcore.so
```

The whole suite (it brings up servicemanager by itself):

```bash
cd <repo root> && ./tools/runAllTests.sh -s -o /home/xilong/hd8t/tmp/suite-xxx
```

## 6. Adding another kind of permission

1. Add a `coclass CXxxPermission` under `libcore/cdl`, with `IPermission` in its interface list (plus `IGuard` when it is to stand before something) and `ISerializable`;
2. Write the class under `libcore/inc/como/...`: `class CXxxPermission : public BasicPermission` (or derive from `Permission` directly when even the name rules differ);
3. Override `GetActions` and `Implies` as needed: **another kind is always answered false**, and inside the kind the decision is its own;
4. Validate the construction the way Java does: a name that is not there at all answers `E_NULL_POINTER_EXCEPTION`, an action that is not `read` / `write` answers `E_ILLEGAL_ARGUMENT_EXCEPTION` (an empty name is let through in this tree, see section 7);
5. Put its `New` into a test: at least "covered by its own kind, not covered by another kind, name wildcards, action bits, nothing at all refused".

## 7. Known boundaries (differences from Java, not defects to be fixed)

- **An empty name is allowed**: Java's `BasicPermission` throws `IllegalArgumentException` for `""`; this tree follows the `Permission` contract (only a name that is not there at all is refused), and `testRuntimePermission` locks that in.
- **A read-only collection refuses with `E_UNSUPPORTED_OPERATION_EXCEPTION`** where Java answers `SecurityException`; this tree has no `E_SECURITY_EXCEPTION` family and chose "the operation is not supported". `E_SECURITY_EXCEPTION` is named in the `IGuard` contract but there is no such error code yet.
- **`Permissions::Add(nullptr)` is refused before the read-only check**: Java reads the read-only flag and dereferences afterwards, so the two sides differ when both wrongs are present at once. No case locks this (each of the two is asked on its own).
- **`GetElements` hands out a snapshot**: JDK 17's `Permissions.elements()` at the `Permissions` level does see permissions added afterwards (each sub-collection has its own enumeration); here what is handed out does not change. Both are "what stood there when it was asked"; the case only asserts that reading does not empty the collection, not what is added afterwards.
- **There is no `AllPermission` / `UnresolvedPermission` / `AccessController` / `AccessControlContext`**: this family is the two concrete permissions above plus one mixed collection. `ISecurityManager` is only a contract, with no implementation.

## 8. A trap that has been fixed (kept on record)

`Permissions::GetElements` used to **move** the internal `std::vector` into the enumeration:

```cpp
elements = new _Enumeration(std::move(mHeld));   // the old way
```

so "asking what is in it" emptied it, and from then on `Implies` answered false for everything - a permission collection allowed nothing once it had been read. What is handed out now is a copy, and `AGatheringAnswersEverythingThatWasPutIntoIt` in `testPermission` guards it: after one reading the four rows are still held, `a/read` and `createClassLoader` are still allowed, and `a/write` still is not.

`CPropertyPermission` used to keep no actions either (`GetActions()` answered the empty text and `Implies` compared names only), which disagreed with its own CDL, where the actions are `read` and `write` and an action it does not know answers `E_ILLEGAL_ARGUMENT_EXCEPTION`. It now follows Java: the action bits, the canonical text, and the containment of the bits.

## 9. Where an id comes from

An interface is asked by an `InterfaceID`, a coclass by a `CoclassID`, a component by a `ComponentID`, and none of them is a number somebody made up: each is the `CityHash128` of a fully qualified name. The runtime answers all three from the names (`como/runtime/util/comoobj.cpp`, declared `COM_PUBLIC` in `como/runtime/util/comoobj.h`):

```cpp
ComponentID ComponentIDfromName(String name, const char* uri);
CoclassID   CoclassIDfromName(String namespaceAndName, const ComponentID* componentID);
InterfaceID InterfaceIDfromName(String namespaceAndName, const ComponentID* componentID);
```

What is hashed is what the generator hashed when it wrote the constants into the metadata: the module name for a component (`libcore`), `namespace::Name` for a coclass (`como::util::CPropertyPermission`) and for an interface (`como::security::IPermission`). So a client that knows only the names computes the same ids the generated `IID_*` and `CID_*` constants stand for, and `AnIdIsWhatTheNamesMakeIt` asserts exactly that for the component, the three coclasses and the three interfaces used here. Every other case in this file asks for its interface by name, through `TheInterfaceIDOf`, rather than by the generated constant.

Two details worth knowing:

- **The UUID is what makes two ids equal.** `operator==` on `InterfaceID` / `CoclassID` / `ComponentID` (`como/runtime/type/comotypes.h`) compares the sixteen bytes of the UUID and nothing else, so the component a name belongs to is not part of the identity and a computed id works wherever a generated one does.
- **`IID_IInterface` is the exception**: it is not a hash of a name but the reserved `00000000-0000-0000-0000-000000000001` (`como/runtime/comoids.cpp`) that the runtime hands out itself, so the one call in this file that asks for `IInterface` uses the constant.
