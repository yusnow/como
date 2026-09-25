# COMO Runtime Public API Documentation

> **Generated from COM_PUBLIC exports** | Last Updated: 2026-05-03

---

## Table of Contents

1. [Overview](#1-overview)
2. [Core Types](#2-core-types)
3. [Object & Reference Management](#3-object--reference-management)
4. [String Operations](#4-string-operations)
5. [Component Model APIs](#5-component-model-apis)
6. [RPC & Marshaling](#6-rpc--marshaling)
7. [Reflection APIs](#7-reflection-apis)
8. [Configuration & Context](#8-configuration--context)
9. [Logging](#9-logging)
10. [Utility Classes](#10-utility-classes)
11. [Error Codes](#11-error-codes)

---

## 1. Overview

The COMO Runtime provides a component-oriented C++ framework with:
- **Component Model**: COM-like interface-based programming
- **Reference Counting**: Automatic memory management via `RefBase`
- **RPC Framework**: Cross-process/inter-machine communication via ZeroMQ
- **Reflection**: Runtime metadata inspection
- **Thread Safety**: Built-in synchronization primitives

### Header File Organization

```
como/runtime/
├── comoerror.h          # Error codes
├── comotypes.h          # Core types (UUID, IDs, etc.)
├── comodef.h           # Macros (COM_PUBLIC, interface decl)
├── comointfs.h         # Core interfaces (IInterface, IObject)
├── comostring.h         # String class
├── comoshbuf.h         # SharedBuffer
├── comoref.h           # RefBase, LightRefBase
├── comoobj.h           # Object class
├── comoobjapi.h        # Component creation APIs
├── comorpc.h           # RPC APIs
├── comoreflapi.h       # Reflection APIs
├── ComoConfig.h        # Runtime configuration
├── ComoContext.h       # Runtime context
├── ComoerrorHelper.h   # Error helper
├── comolog.h           # Logger
└── util/
    ├── comolock.h      # Spinlock
    ├── DebugUtils.h     # Debug utilities
    ├── IP_Utils.h       # IP utilities
    ├── MarshalUtils.h   # Marshaling utilities
    ├── RuntimeMonitor.h # Runtime monitoring
    └── ...
```

---

## 2. Core Types

### 2.1 Basic Type Aliases

| Type | Description |
|------|-------------|
| `Byte` | `signed char` |
| `Short` | `short` (16-bit) |
| `Integer` | `int` (32-bit) |
| `Long` | `long long` (64-bit) |
| `Float` | `float` |
| `Double` | `double` |
| `Char` | `char32_t` (UTF-32) |
| `Boolean` | `bool` |
| `HANDLE` | `uintptr_t` |
| `ECode` | Error/status code |

### 2.2 UUID Types

**File**: `comotypes.h`

```cpp
struct UUID {
    unsigned int mData1;
    unsigned short mData2;
    unsigned short mData3;
    unsigned char mData4[8];
};
```

### 2.3 Component Identifiers

```cpp
struct CoclassID {
    UUID            mUuid;
    const ComponentID* mCid;
    static const CoclassID Null;
};

struct InterfaceID {
    UUID            mUuid;
    const ComponentID* mCid;
    static const InterfaceID Null;
};

struct ComponentID {
    UUID    mUuid;
    const char* mUri;  // e.g., "http://como.org/comort.so"
};
```

### 2.4 UUID Utility Functions

**File**: `comotypes.h`

```cpp
// Convert UUID to string representation
COM_PUBLIC extern String DumpUUID(
    /* [in] */ const UUID& id);

// Hash UUID for use in hash tables
COM_PUBLIC extern Long HashUUID(
    /* [in] */ const UUID& key);

// Clone/release identifier memory
COM_PUBLIC extern CoclassID CloneCoclassID(
    /* [in] */ const CoclassID& kid);

COM_PUBLIC extern InterfaceID CloneInterfaceID(
    /* [in] */ const InterfaceID& iid);

COM_PUBLIC extern ComponentID CloneComponentID(
    /* [in] */ const ComponentID& cid);

COM_PUBLIC extern void ReleaseCoclassID(
    /* [in] */ const CoclassID& kid);

COM_PUBLIC extern void ReleaseInterfaceID(
    /* [in] */ const InterfaceID& iid);

COM_PUBLIC extern void ReleaseComponentID(
    /* [in] */ const ComponentID& cid);
```

### 2.5 TypeKind Enum

**File**: `comotypekind.h`

```cpp
enum class TypeKind {
    Unknown = 0,
    Char = 1,
    Byte = 2,
    Short = 3,
    Integer = 4,
    Long = 5,
    Float = 6,
    Double = 7,
    Boolean = 8,
    String = 9,
    Array = 16,
    Interface = 17,
    Coclass = 18,
    Triple = 19,
    TypeKind = 20,
};

class COM_PUBLIC TypeKindHelper {
public:
    static const char* GetTypeName(TypeKind type);
};
```

### 2.6 Triple Struct

**File**: `comotypes.h`

```cpp
struct COM_PUBLIC Triple {
    Triple();
    Triple(/* [in] */ const Triple& other);
    Triple(/* [in] */ Triple&& other);

    void AllocData(/* [in] */ Long dataSize);
    void FreeData();

    Triple& operator=(/* [in] */ const Triple& other);
    Triple& operator=(/* [in] */ Triple&& other);

    void*     mData;
    Long      mSize;
    TypeKind  mType;
};
```

---

## 3. Object & Reference Management

### 3.1 IInterface (Base Interface)

**File**: `comotypes.h`

```cpp
interface IInterface {
    virtual Integer AddRef(/* [in] */ HANDLE id = 0) = 0;
    virtual Integer Release(/* [in] */ HANDLE id = 0) = 0;
    virtual IInterface* Probe(/* [in] */ const InterfaceID& iid) = 0;
    virtual ECode GetInterfaceID(
        /* [in] */ IInterface* object,
        /* [out] */ InterfaceID& iid) = 0;

    inline static IInterface* Probe(/* [in] */ IInterface* object);
    inline static Boolean Equals(/* [in] */ IInterface* object1,
                                  /* [in] */ IInterface* object2);
};
```

### 3.2 RefBase (Strong Reference Counting)

**File**: `comoref.h`

```cpp
class COM_PUBLIC RefBase {
public:
    // Reference counting
    Integer IncStrong(/* [in] */ const void* id) const;
    Integer DecStrong(/* [in] */ const void* id) const;
    Integer ForceIncStrong(/* [in] */ const void* id) const;
    Integer GetStrongCount() const;

    // Convenience methods (call IncStrong/DecStrong)
    inline Integer AddRef(/* [in] */ HANDLE id = 0);
    inline Integer Release(/* [in] */ HANDLE id = 0);

    // Weak reference support
    class WeakRef {
    public:
        RefBase* GetRefBase() const;
        void IncWeak(/* [in] */ const void* id);
        void DecWeak(/* [in] */ const void* id);
        Boolean AttemptIncStrong(/* [in] */ const void* id);
        Boolean AttemptIncWeak(/* [in] */ const void* id);
        Integer GetWeakCount() const;
        void PrintRefs(const char* objInfo) const;
        void TrackMe(/* [in] */ Boolean enable,
                     /* [in] */ Boolean retain);
    };

    WeakRef* CreateWeak(/* [in] */ const void* id) const;
    WeakRef* GetWeakRefs() const;

    // Lifecycle callbacks (override in subclasses)
    virtual void OnFirstRef(/* [in] */ const void* id);
    virtual void OnLastStrongRef(/* [in] */ const void* id);
    virtual Boolean OnIncStrongAttempted(
        /* [in] */ Integer flags,
        /* [in] */ const void* id);
    virtual void OnLastWeakRef(/* [in] */ const void* id);

    void ExtendObjectLifetime(/* [in] */ Integer mode);

    // Debug support
    inline void PrintRefs(const char* objInfo) const;
    inline void TrackMe(/* [in] */ Boolean enable,
                        /* [in] */ Boolean retain);
    inline void SetFunFreeMem(FREE_MEM_FUNCTION func,
                              Short shortPara);

protected:
    RefBase();
    virtual ~RefBase();

    enum OBJECT_LIFETIME {
        OBJECT_LIFETIME_STRONG = 0x0000,
        OBJECT_LIFETIME_WEAK   = 0x0001,
        OBJECT_LIFETIME_MASK   = 0x0001
    };
};
```

### 3.3 LightRefBase (Lightweight Reference Counting)

**File**: `comoref.h`

```cpp
class COM_PUBLIC LightRefBase {
public:
    LightRefBase();
    virtual ~LightRefBase();

    Integer AddRef(/* [in] */ HANDLE id = 0);
    Integer Release(/* [in] */ HANDLE id = 0);
    Integer GetStrongCount() const;
    void SetFunFreeMem(FREE_MEM_FUNCTION func, Short shortPara);

    IInterface* Probe(/* [in] */ const InterfaceID& iid) const;
    ECode GetInterfaceID(/* [in] */ IInterface* object,
                         /* [out] */ InterfaceID& iid) const;

private:
    mutable std::atomic<Integer> mCount;
    HANDLE funFreeMem;
};
```

### 3.4 WeakReferenceImpl

**File**: `comoref.h`

```cpp
class COM_PUBLIC WeakReferenceImpl
    : public LightRefBase
    , public IWeakReference {
public:
    WeakReferenceImpl(/* [in] */ IInterface* object,
                      /* [in] */ RefBase::WeakRef* ref);
    ~WeakReferenceImpl();

    COMO_INTERFACE_DECL();

    ECode Resolve(/* [in] */ const InterfaceID& iid,
                  /* [out] */ IInterface** object) override;
};
```

### 3.5 Object Class

**File**: `comoobj.h`

```cpp
class COM_PUBLIC Object
    : public RefBase
    , public IObject
    , public IWeakReferenceSource {
public:
    COMO_INTERFACE_DECL();

    // Metadata attachment
    ECode AttachMetadata(/* [in] */ IMetaComponent* component,
                         /* [in] */ const String& coclassName) override;

    // Class information
    ECode GetCoclassID(/* [out] */ CoclassID& cid) override;
    ECode GetCoclass(/* [out] */ AutoPtr<IMetaCoclass>& klass) override;
    static ECode GetCoclassID(/* [in] */ IInterface* obj,
                              /* [out] */ CoclassID& cid);
    static AutoPtr<IMetaCoclass> GetCoclass(/* [in] */ IInterface* obj);
    static String GetCoclassName(/* [in] */ IInterface* obj);
    static String GetCoclassName(/* [in] */ Object* obj);

    // Hash & equality
    ECode GetHashCode(/* [out] */ Long& hash) override;
    ECode GetCRC64(/* [out] */ Long& crc64) override;
    ECode Equals(/* [in] */ IInterface* obj,
                 /* [out] */ Boolean& same) override;
    static Long GetHashCode(/* [in] */ IInterface* obj);
    static Long GetHashCode(/* [in] */ Object* obj);
    static Long GetCRC64(/* [in] */ IInterface* intf);
    static Long GetCRC64(/* [in] */ Object* obj);
    static Boolean Equals(/* [in] */ IInterface* obj1,
                          /* [in] */ IInterface* obj2);

    // String representation
    ECode ToString(/* [out] */ String& desc) override;
    static String ToString(/* [in] */ IInterface* obj);

    // Object observer
    ECode SetObjectObserver(/* [in] */ IObjectObserver* observer) override;

    // Weak reference
    ECode GetWeakReference(/* [out] */ AutoPtr<IWeakReference>& wr) override;
    static AutoPtr<IWeakReference> GetWeakReference(
        /* [in] */ IInterface* obj);

    // Type checking
    static Boolean InstanceOf(/* [in] */ IInterface* obj,
                              /* [in] */ const CoclassID& cid);
    static Boolean InstanceOf(/* [in] */ Object* obj,
                              /* [in] */ const CoclassID& cid);

    // Function safety (ISO 26262)
    static String GetFuncSafetySetting(/* [in] */ IInterface* obj);

    // Lifecycle callbacks
    void OnFirstRef(/* [in] */ const void* id) override;
    void OnLastStrongRef(/* [in] */ const void* id) override;
    void OnLastWeakRef(/* [in] */ const void* id) override;
    inline void SetObjSize(Integer objSize);

    // Debug support
    void TrackMe(/* [in] */ Boolean enable,
                  /* [in] */ Boolean retain);
    void PrintRefs(const char* objInfo) const;

    // Type conversions
    inline static Object* From(IObject* obj);
    inline static void* ObjToRefBasePtr(IObject* obj);
    inline static void* IntfToRefBasePtr(IInterface* intf);
};
```

### 3.6 ClassObject

**File**: `comoclsobj.h`

```cpp
class COM_PUBLIC ClassObject
    : public Object
    , public IClassObject {
public:
    COMO_INTERFACE_DECL();

    ECode AttachMetadata(/* [in] */ IMetaComponent* component) override;
    ECode GetMetadata(/* [out] */ AutoPtr<IMetaComponent>& mc) override;
    // ... other IClassObject methods
};
```

### 3.7 ID Generator Functions

**File**: `comoobj.h`

```cpp
// Generate ComponentID from module name
COM_PUBLIC ComponentID ComponentIDfromName(String name,
                                          const char* uri);

// Generate CoclassID from namespace::name
COM_PUBLIC CoclassID CoclassIDfromName(String namespaceAndName,
                                        const ComponentID* componentID);

// Generate InterfaceID from namespace::name
COM_PUBLIC InterfaceID InterfaceIDfromName(String namespaceAndName,
                                          const ComponentID* componentID);
COM_PUBLIC InterfaceID InterfaceIDfromNameWithMemArea(String namespaceAndName,
                                                     Short iMemArea);
COM_PUBLIC InterfaceID InterfaceIDWithMemArea(const InterfaceID& iid,
                                              Short iMemArea);
```

---

## 4. String Operations

**File**: `comostring.h`

```cpp
class COM_PUBLIC String {
public:
    // Constructors
    String();
    String(/* [in] */ const char* string);
    String(/* [in] */ const char* string, /* [in] */ Integer byteSize);
    String(/* [in] */ const String& other);
    String(/* [in] */ String&& other);
    String(/* [in] */ const Array<Char>& charArray,
           /* [in] */ Integer start = 0);
    String(/* [in] */ const Array<Byte>& bytes,
           /* [in] */ Integer start,
           /* [in] */ Integer length);
    ~String();

    // Property checks
    inline Boolean IsNull() const;
    inline Boolean IsEmpty() const;
    Integer GetLength() const;
    Integer GetUTF16Length(/* [in] */ Integer start = 0) const;
    Integer GetByteLength() const;
    Long GetHashCode() const;

    // Accessors
    inline const char* string() const;
    inline operator const char*() const;
    Char GetChar(/* [in] */ Integer index) const;
    Array<Char> GetChars(/* [in] */ Integer start = 0) const;
    ECode GetChars(/* [in] */ Integer srcBegin,
                   /* [in] */ Integer srcEnd,
                   /* [out] */ Array<Char>& dst,
                   /* [in] */ Integer dstBegin) const;
    Array<Short> GetUTF16Chars(/* [in] */ Integer start = 0) const;
    ECode GetUTF16Chars(/* [in] */ Integer srcBegin,
                        /* [in] */ Integer srcEnd,
                        /* [out] */ Array<Short>& dst,
                        /* [in] */ Integer dstBegin) const;

    // Comparison
    inline Integer Compare(/* [in] */ const String& other) const;
    Integer Compare(/* [in] */ const char* string) const;
    Integer CompareIgnoreCase(/* [in] */ const char* string) const;
    inline Integer CompareIgnoreCase(/* [in] */ const String& other) const;
    inline Boolean Equals(/* [in] */ const String& other) const;
    inline Boolean Equals(/* [in] */ const char* string) const;
    inline Boolean EqualsIgnoreCase(/* [in] */ const String& other) const;
    inline Boolean EqualsIgnoreCase(/* [in] */ const char* string) const;

    // Region matching
    Boolean RegionMatches(/* [in] */ Integer toffset,
                          /* [in] */ const String& other,
                          /* [in] */ Integer ooffset,
                          /* [in] */ Integer len) const;
    inline Boolean RegionMatches(/* [in] */ Integer toffset,
                                  /* [in] */ const char* string,
                                  /* [in] */ Integer ooffset,
                                  /* [in] */ Integer len) const;
    Boolean RegionMatchesIgnoreCase(/* [in] */ Integer toffset,
                                    /* [in] */ const String& other,
                                    /* [in] */ Integer ooffset,
                                    /* [in] */ Integer len) const;
    inline Boolean RegionMatchesIgnoreCase(
        /* [in] */ Integer toffset,
        /* [in] */ const char* other,
        /* [in] */ Integer ooffset,
        /* [in] */ Integer len) const;

    // Searching
    Integer IndexOf(/* [in] */ Char c,
                    /* [in] */ Integer fromCharIndex = 0) const;
    inline Integer IndexOf(/* [in] */ const String& other,
                            /* [in] */ Integer fromCharIndex = 0) const;
    Integer IndexOf(/* [in] */ const char* string,
                    /* [in] */ Integer fromCharIndex = 0) const;
    Integer LastIndexOf(/* [in] */ Char c) const;
    Integer LastIndexOf(/* [in] */ Char c,
                        /* [in] */ Integer fromCharIndex) const;
    inline Integer LastIndexOf(/* [in] */ const String& other) const;
    inline Integer LastIndexOf(/* [in] */ const String& other,
                               /* [in] */ Integer fromCharIndex) const;
    Integer LastIndexOf(/* [in] */ const char* string) const;
    Integer LastIndexOf(/* [in] */ const char* string,
                        /* [in] */ Integer fromCharIndex) const;

    // Prefix/Suffix
    inline Boolean StartsWith(/* [in] */ const String& prefix) const;
    inline Boolean StartsWith(/* [in] */ const char* prefix) const;
    Boolean EndsWith(/* [in] */ const String& prefix) const;
    inline Boolean EndsWith(/* [in] */ const char* prefix) const;
    inline Boolean Contains(/* [in] */ const String& other) const;
    inline Boolean Contains(/* [in] */ const char* string) const;

    // Substring
    inline String Substring(/* [in] */ Integer charStart) const;
    String Substring(/* [in] */ Integer charStart,
                     /* [in] */ Integer charEnd) const;

    // Modification (return new String)
    String ToLowerCase() const;
    String ToUpperCase() const;
    String Replace(/* [in] */ Char oldChar,
                   /* [in] */ Char newChar) const;
    inline String Replace(/* [in] */ const String& target,
                          /* [in] */ const String& replacement) const;
    String Replace(/* [in] */ const char* target,
                   /* [in] */ const char* replacement) const;
    String Trim() const;
    String TrimStart() const;
    String TrimEnd() const;

    // Index conversion
    Integer ToByteIndex(/* [in] */ Integer charIndex,
                        /* [in] */ Integer* charByteSize = nullptr) const;
    Integer ToCharIndex(/* [in] */ Integer byteIndex,
                        /* [in] */ Integer* charByteSize = nullptr) const;

    // Capacity management
    ECode Reserve(/* [in] */ size_t newCapacity);
    size_t GetCapacity() const;

    // Static utilities
    static String Format(/* [in] */ const char* format, ...);
    static String ValueOf(/* [in] */ Char c);
    static String ValueOf(/* [in] */ const Array<Char>& charArray);
    static String ValueOf(/* [in] */ const Array<Char>& charArray,
                          /* [in] */ Integer start,
                          /* [in] */ Integer length);
    inline static Boolean IsASCII(/* [in] */ char c);
    static Integer UTF8SequenceLengthNonASCII(/* [in] */ char b0);
    inline static Integer UTF8SequenceLength(/* [in] */ char b0);
    static Integer GetByteSize(/* [in] */ Char c);
    static void WriteUTF8Bytes(/* [in] */ char* dst,
                                 /* [in] */ Char c,
                                 /* [in] */ Integer bytes);

    // Operators
    String& operator=(/* [in] */ const String& other);
    String& operator=(/* [in] */ String&& other);
    String& operator=(/* [in] */ const char* string);
    String& operator+= (/* [in] */ const String& other);
    String& operator+= (/* [in] */ const char* string);
};

// Free functions
inline String operator+(/* [in] */ const String& string1,
                         /* [in] */ const String& string2);
inline String operator+(/* [in] */ const String& string1,
                         /* [in] */ const char* string2);
inline String operator+(/* [in] */ const String& string1, Char c);
```

---

## 5. Component Model APIs

**File**: `comoobjapi.h`

```cpp
namespace como {

// Create object instance from CID
EXTERN_C COM_PUBLIC ECode CoCreateObjectInstance(
    /* [in] */ const CoclassID& cid,
    /* [in] */ const InterfaceID& iid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ IInterface** object);

// Get class factory for a component
EXTERN_C COM_PUBLIC ECode CoAcquireClassFactory(
    /* [in] */ const CoclassID& cid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IClassObject>& object);

// Bootstrap class loader operations
EXTERN_C COM_PUBLIC ECode CoGetBootClassLoader(
    /* [out] */ AutoPtr<IClassLoader>& loader);

EXTERN_C COM_PUBLIC ECode CoSetSystemClassLoader(
    /* [out] */ IClassLoader* loader);

// Get metacoclass by class name
EXTERN_C COM_PUBLIC ECode CoClassForName(
    /* [in] */ String& namespaceAndName,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaCoclass>& mc);

// Set runtime ID
EXTERN_C COM_PUBLIC ECode CoSetRuntimeID(
    /* [in] */ Short iRuntimeID);

} // namespace como
```

---

## 6. RPC & Marshaling

**File**: `comorpc.h`

```cpp
namespace como {

constexpr Integer RPC_MAGIC_NUMBER = 0x7a79636f;

EXTERN_C COM_PUBLIC ECode CoCreateParcel(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IParcel>& parcel);

EXTERN_C COM_PUBLIC ECode CoCreateInterfacePack(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterfacePack>& ipack);

EXTERN_C COM_PUBLIC ECode CoCreateProxy(
    /* [in] */ IInterfacePack* ipack,
    /* [in] */ RPCType type,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IProxy>& proxy);

EXTERN_C COM_PUBLIC ECode CoCreateStub(
    /* [in] */ IInterface* object,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IStub>& stub);

EXTERN_C COM_PUBLIC ECode CoMarshalInterface(
    /* [in] */ IInterface* object,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterfacePack>& ipack);

EXTERN_C COM_PUBLIC ECode CoUnmarshalInterface(
    /* [in] */ IInterfacePack* ipack,
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IInterface>& object);

EXTERN_C COM_PUBLIC ECode CoUnregisterImportObject(
    /* [in] */ RPCType type,
    /* [in] */ Long channel);

EXTERN_C COM_PUBLIC ECode CoStopAll();

} // namespace como
```

### 6.1 MarshalUtils

**File**: `monitor/MarshalUtils.h`

```cpp
class COM_PUBLIC MarshalUtils {
public:
    static ECode UnMarshalArguments(
        /* [in] */ IMetaMethod* method,
        /* [in] */ IParcel* argParcel,
        /* [out] */ String& strBuffer);

    static ECode UnUnmarshalResults(
        /* [in] */ IMetaMethod* method,
        /* [in] */ IParcel* resParcel,
        /* [out] */ String& strBuffer);
};
```

---

## 7. Reflection APIs

**File**: `comoreflapi.h`

```cpp
namespace como {

// Get component metadata from file path
EXTERN_C COM_PUBLIC ECode CoGetComponentMetadataWithPath(
    /* [in] */ const String& path,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc);

// Get component metadata from ComponentID
EXTERN_C COM_PUBLIC ECode CoGetComponentMetadata(
    /* [in] */ const ComponentID& cid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc);

// Get component metadata from file descriptor
EXTERN_C COM_PUBLIC ECode CoGetComponentMetadataFromFile(
    /* [in] */ HANDLE fd,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc);

// Get component metadata from byte array
EXTERN_C COM_PUBLIC ECode CoGetComponentMetadataFromBytes(
    /* [in] */ const Array<Byte>& data,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaComponent>& mc);

// Get metacoclass by CoclassID
EXTERN_C COM_PUBLIC ECode CoGetCoclassMetadata(
    /* [in] */ const CoclassID& cid,
    /* [in] */ IClassLoader* loader,
    /* [out] */ AutoPtr<IMetaCoclass>& mc);

} // namespace como
```

---

## 8. Configuration & Context

### 8.1 ComoConfig

**File**: `ComoConfig.h`

```cpp
class COM_PUBLIC ComoConfig {
public:
    ComoConfig();

    // ZeroMQ endpoint management
    static std::string AddZeroMQEndpoint(std::string serverName,
                                         std::string endpoint);
    static std::string GetZeroMQEndpoint(std::string serverName);

    // Thread pool configuration
    static int ThreadPool_MAX_THREAD_NUM;
    static int ThreadPool_MAX_DBUS_DISPATCHER;
    static int ThreadPoolChannelInvoke_MAX_THREAD_NUM;
    static int ThreadPoolZmqActor_MAX_THREAD_NUM;
    static int ThreadPoolZmqActor_RC_THREAD_NUM;

    // DBus configuration
    static int  DBUS_CONNECTION_MAX_NUM;
    static long DBUS_BUS_CHECK_EXPIRES_PERIOD;
    static long DBUS_BUS_SESSION_EXPIRES;

    // Task expiration (milliseconds)
    static Long TPCI_TASK_EXPIRES;  // Thread Pool Channel Invoke
    static Long TPZA_TASK_EXPIRES;  // Thread Pool ZMQ Actor

    // Endpoints
    static char* localhostTcpEndpoint;
    static char* localhostInprocEndpoint;

    // Logging
    static int Logger_sLevel;

    // Worker list
    static int MAX_SIZE_WorkerList;

    // DSA (Domain Specific Architecture) callbacks
    static CpuInvokeDsa cpuInvokeDsa[MAX_DSA_IN_ONE_SYSTEM];

    // Server name to endpoint mapping
    static std::map<std::string, ServerNodeInfo*> ServerNameEndpointMap;
    static Mutex CZMQUtils_ContextLock;

    // Memory pool configuration
    static FSCP_MEM_AREA_INFO FscpMemAreaInfo[];
    static int numFscpMemAreaInfo;

    // PhxPaxos
    static std::string sPhxPaxosDataPath;

    // Object pool sizes
    static int POOL_SIZE_Parcel;
    static int POOL_SIZE_InterfacePack;
    static int POOL_SIZE_Channel;
    static int POOL_SIZE_Proxy;
    static int POOL_SIZE_InterfaceProxy;

    // Buffer pool
    static CMemPoolSet::MemPoolItem itemsSharedBuffer[];
    static int numSharedBuffer;
    static int unitNumGeneralBuffer;
    static int unitSizeGeneralBuffer;

    // Parcel size limit
    static int MAX_SIZE_Parcel;

    // ZMQ socket heap size (1KB default)
    static constexpr int ZMQ_SOCKETS_HEAPSIZE = (1 << 10);
};
```

### 8.2 ComoContext

**File**: `ComoContext.h`

```cpp
class COM_PUBLIC ComoContext {
public:
    ComoContext();

    // Global singleton access
    static ComoContext*     gComoContext;
    static pthread_mutex_t  gContextLock;
    static LamportClock*    gLamportClock;

    // Worker threads (RTOS mode)
#ifdef COMO_FUNCTION_SAFETY_RTOS
    static pthread_t gThreadsWorking[MAX_NUM_THREADS_WORKING];
#else
    static pthread_t* gThreadsWorking;
#endif
    static int gThreadsWorkingNum;

    // Memory area management
    Short               iCurrentMemArea;
    COMO_MALLOC         funComoMalloc;
    FREE_MEM_FUNCTION   freeMemInArea;

    Mutex contextLock;

    // PhxPaxos EchoServer
    static void* gEchoServer;
    static int   socketTCP;

    // Memory function configuration
    static ECode SetGctxMemFun(COMO_MALLOC mimalloc,
                                FREE_MEM_FUNCTION mifree);

    // Runtime mutex/condition for startup sequencing
    static std::mutex mutex_ComoRuntime;
    static std::condition_variable cv_ComoRuntime;
    static bool started_ComoRuntime;

    // Runtime lifecycle
    static ECode Start_ComoRuntime();
    static ECode Stop_ComoRuntime();
    static ECode Wait_Starting_ComoRuntime();
};
```

---

## 9. Logging

**File**: `comolog.h`

```cpp
class COM_PUBLIC Logger {
public:
    Logger();
    ~Logger();

    // Logging methods (printf-style format)
    static void D(/* [in] */ const char* tag,
                  /* [in] */ const char* format, ...);
    static void E(/* [in] */ const char* tag,
                  /* [in] */ const char* format, ...);
    static void V(/* [in] */ const char* tag,
                  /* [in] */ const char* format, ...);
    static void W(/* [in] */ const char* tag,
                  /* [in] */ const char* format, ...);
    static void Log(/* [in] */ int level,
                    /* [in] */ const char* tag,
                    /* [in] */ const char* format, ...);
    static void Log(/* [in] */ int level,
                    /* [in] */ const char* tag,
                    /* [in] */ const char* format,
                    /* [in] */ va_list argList);

    // Configuration
    static void SetLevel(/* [in] */ int level);
    static int GetLevel();

    static void SetSamplingTag(/* [in] */ const char* szSamplingTag_);
    static void SetKeywords(/* [in] */ const char* keyword_str);

    // Monitoring
    static void Monitor(/* [out] */ char* buffer,
                        /* [in] */ int bufSize,
                        /* [in] */ const char* tag);

    // Custom log writer
    static void SetLoggerWriteLog(LoggerWriteLog loggerWriteLog);

public:
    // Log levels
    static constexpr int ASSERT  = 0;
    static constexpr int ERROR   = 1;
    static constexpr int WARNING = 2;
    static constexpr int INFO    = 3;
    static constexpr int DEBUG   = 4;
    static constexpr int VERBOSE = 5;
};

// Convenience macros (disable with DISABLE_LOGGER)
#define Logger_D  Logger::D
#define Logger_E  Logger::E
#define Logger_V  Logger::V
#define Logger_W  Logger::W
#define Logger_Log Logger::Log
```

---

## 10. Utility Classes

### 10.1 Spinlock

**File**: `util/comolock.h`

```cpp
class COM_PUBLIC Spinlock {
public:
    constexpr Spinlock() = default;

    void Lock();
    Boolean TryLock();
    void Unlock();

private:
    std::atomic<Boolean> mLocked{false};  // Platform-specific
};
```

### 10.2 SharedBuffer

**File**: `comoshbuf.h`

```cpp
class COM_PUBLIC SharedBuffer {
public:
    enum { eKeepStorage = 0x00000001u };

    // Allocation
    static SharedBuffer* Alloc(/* [in] */ size_t size);
    static void Dealloc(/* [in] */ const SharedBuffer* released);

    // Data access
    inline const void* GetData() const;
    inline void* GetData();
    inline size_t GetSize() const;
    inline size_t SetSize(size_t size);
    inline size_t GetCapacity() const;

    // Navigation
    inline static SharedBuffer* GetBufferFromData(/* [in] */ void* data);
    inline static const SharedBuffer* GetBufferFromData(/* [in] */ const void* data);
    inline static size_t GetSizeFromData(/* [in] */ const void* data);

    // Editing
    SharedBuffer* Edit() const;              // Get writable copy
    SharedBuffer* EditResize(/* [in] */ size_t size) const;
    SharedBuffer* AttemptEdit() const;       // Fail if copy needed
    SharedBuffer* Reset(/* [in] */ size_t size) const;
    SharedBuffer* Reserve(/* [in] */ size_t newCapacity) const;

    // Reference counting
    int32_t AddRef() const;
    int32_t Release(/* [in] */ uint32_t flags = 0) const;
    inline bool OnlyOwner() const;

public:
    static CMemPoolSet* memPoolSet;
};
```

### 10.3 ComoerrorHelper

**File**: `ComoerrorHelper.h`

```cpp
typedef struct tagComoEcError {
    ECode ec;
    const char* info;
} ComoEcError;

class COM_PUBLIC ComoerrorHelper {
public:
    static const char* GetEcErrorInfo(ECode ec);
    static int RegisterEcErrors(ComoEcError* ecErrors, int num);
};
```

### 10.4 CCheckpoint

**File**: `util/CCheckpoint.h`

```cpp
class COM_PUBLIC CCheckpoint
    : public ICheckpoint {
public:
    explicit CCheckpoint(Integer ckpointId);

    ECode Execute() override;
    ECode ExecuteStr(/* [in] */ const String& arg) override;

private:
    Integer mCkpointId;
};
```

### 10.5 StrToX_Hashmap

**File**: `util/StrToX_Hashmap.h`

```cpp
class COM_PUBLIC StrToX_Hashmap {
public:
    StrToX_Hashmap(void* heap, size_t heaplen);

    char** vHashmap(char* key, bool wantToFind=false);
    char** vHashmap_stdstring(std::string* key_stdstring,
                               char** pvalue,
                               bool wantToFind=false);

    static char** hashmap(char* key, void* heap, ptrdiff_t* heaplen);
};
```

### 10.6 DebugUtils

**File**: `util/DebugUtils.h`

```cpp
class COM_PUBLIC DebugUtils {
public:
    // Hex dump
    static int HexDump(char* bufStr, int bufSize, void* addr, int len);

    // AutoPtr inspection (debug)
    static void AutoPtrInspect(void* autoPtr, void* AuptrMPtr,
                               char* logTAG,
                               const char* file,
                               const char* func,
                               int line);

    static void AutoPtrRefBaseInspect(void* autoPtr, IInterface* intf,
                                      const char* logTAG,
                                      const char* file,
                                      const char* func,
                                      int line);

    // System info
    static void GetMemoryInfo(LinuxMemInfo& memInfo);
    static float GetCpuUsage();
    static float GetDiskUsage(const char* disk);
};

// Debug macros
#define AutoPtrINSPECT(autoPtr, logTAG) \
    DebugUtils::AutoPtrInspect(...)

#define AutoPtrRefBaseINSPECT(autoPtr, logTAG) \
    DebugUtils::AutoPtrRefBaseInspect(...)
```

### 10.7 IP_Utils

**File**: `util/IP_Utils.h`

```cpp
typedef enum tagIP_Relation {
    IP_BAD_ADDRESS    = 0,
    IP_NOT_LOCAL      = 1,
    IP_IS_LOCAL       = 2,
    IP_IS_LOOPBACK    = 3,
    IP_IS_BROADCAST   = 4,
    IP_IS_MULTICAST   = 5,
    IP_SAME_SUBNET    = 6
} IP_Relation;

class COM_PUBLIC IP_Utils {
public:
    static IP_Relation check_ip_relation(const char* ip_str);
    static bool is_loopback_ip(const char* ip_str);
    static bool is_multicast_ip(const char* ip_str);
    static bool is_broadcast_ip(const char* ip_str);
    static bool is_same_subnet_ip(const char* ip_str);
    static bool is_local_ip(const char* ip_str);
};
```

### 10.8 MiString

**File**: `util/mistring.h`

```cpp
class COM_PUBLIC MiString {
public:
    // Word breaking
    static char* WordBreak(char* string, int& num,
                           char* word[], char* breakChar);

    // String separation
    static char** SeperateStr(char* s, char seperator,
                               char** seeds, int& seedsCapacity);
    static ECode SeperateStr(/* [in] */ char* s,
                               /* [in] */ char seperator,
                               /* [in] */ Integer limit,
                               /* [out, callee] */ Array<String>* strArray);

    // String manipulation
    static char* shrink(char* dst, int dstSize, const char* src);
    static char* cnStrToStr(char* t, char* s, char turnChar, size_t size);
    static char* strZcpy(char* dest, const char* src, size_t maxlen);
    static char* strToSourceC(char* t, char* s, char turnChar);

    // Memory block operations
    static char* MemNewBlockOnce(char* buf, size_t* poolSize,
                                  char** ss, int memSize, ...);
    static char* MemSetBlockOnce(char* pool, size_t poolSize,
                                  char* ss, int memSize, ...);
    static char* MemGetBlockOnce(char* pool, size_t poolSize,
                                 char* ss, int memSize, ...);
};
```

### 10.9 RuntimeMonitor

**File**: `monitor/RuntimeMonitor.h`

```cpp
// Command types for runtime monitoring
enum RTM_CommandType : std::uint16_t {
    CMD_BY_STRING                      = 0x0001U,
    CMD_Server_Activate_InvokeMethod   = 0x0101U,
    CMD_Server_Deactivate_InvokeMethod = 0x0102U,
    CMD_Server_InvokeMethod            = 0x0103U,
    CMD_Server_Dump_InvokeMethod       = 0x0104U,
    CMD_Client_Activate_InvokeMethod   = 0x0201U,
    CMD_Client_Deactivate_InvokeMethod = 0x0202U,
    CMD_Client_InvokeMethod            = 0x0203U,
    CMD_Client_Dump_InvokeMethod       = 0x0204U,
    CMD_Server_CpuMemoryStatus         = 0x0301U,
};

class COM_PUBLIC RuntimeMonitor {
public:
    RuntimeMonitor();
    ~RuntimeMonitor();

    ECode StartRuntimeMonitor();

#ifdef RPC_OVER_ZeroMQ_SUPPORT
    static ECode RuntimeMonitorMsgProcessor(zmq_msg_t& msg,
                                            Array<Byte>& resBuffer);
#endif

    // Constants
    static constexpr int RTM_LOG_BUFFER_SIZE = 32 * 1024;
    static constexpr int RTM_INVOKEMETHOD_QUEUE_SIZE = 16 * 1024;
    static constexpr int RTM_MAX_PARCEL_SIZE = 4 * 1024;

    // Method invocation tracking
    static ECode GetMethodFromRtmInvokeMethod(
        RTM_InvokeMethod* rtm_InvokeMethod,
        IInterface* intf,
        AutoPtr<IMetaMethod>& method);

    static ECode WriteRtmInvokeMethod(Long uuid64, Long serverObjectId,
                                       CoclassID& clsId, InterfaceID iid,
                                       RTM_ParamTransDirection in_out,
                                       Integer methodIndexPlus4,
                                       IParcel* parcel,
                                       RTM_WhichQueue whichQueue);

    static RTM_InvokeMethod* DeserializeRtmInvokeMethod(
        RTM_InvokeMethod* rtm_InvokeMethod,
        size_t bufferSize);

    static ECode DumpRtmInvokeMethod(RTM_InvokeMethod* rtm_InvokeMethod,
                                      String& strBuffer);

    // Logging
    static int WriteLog(const char* log, size_t strLen);

    // Command generation
    static RTM_Command* GenRtmCommand(RTM_CommandType command, Short param,
                                        const Byte* buffer, size_t bufferSize,
                                        Byte* bytesRtmCommand, size_t bytesSize);

    static RTM_Command* GenRtmCommand(RTM_CommandType command, Short param,
                                        const char* cstr,
                                        Byte* bytesRtmCommand, size_t bytesSize);

    static ECode GenRtmCommand(RTM_CommandType command, Short param,
                                 const Byte* buffer, size_t bufferSize,
                                 Array<Byte>& arrayRtmCommand);

    static ECode GenRtmCommand(RTM_CommandType command, Short param,
                                 const char* cstr,
                                 Array<Byte>& arrayRtmCommand);

    // Queue access
    static lwrb_t* rtmLwRB_ServerQueue;
    static lwrb_t* rtmLwRB_ClientQueue;
    static Mutex rtmInvokeMethodServerQueue_Lock;
    static Mutex rtmInvokeMethodClientQueue_Lock;
};

// RAII logger helper
#define RuntimeMonitor_Log() \
    RuntimeMonitor_Log_ __runtimeMonitor_Log_((const char*)__FUNCTION__);

class COM_PUBLIC RuntimeMonitor_Log_ {
public:
    RuntimeMonitor_Log_(const char* functionName);
    ~RuntimeMonitor_Log_();
};
```

### 10.10 ComoFunctionSafetyObject

**File**: `util/ComoFunctionSafetyObject.h`

```cpp
class COM_PUBLIC ComoFunctionSafetyObject
    : public IComoFunctionSafetyObject {
public:
    ComoFunctionSafetyObject();
    ~ComoFunctionSafetyObject();
    ECode AfterConstruction();

    Long GetExpires();
    ECode SetExpires(/* [in] */ Long expires);
    ECode SetLastModifiedInfo();

    // Validation
    ECode IsValid(/* [out] */ Integer& isValid) override;
    ECode InvalidObject(/* [out] */ Integer isValid) override;

    // Checksum
    ECode GetChecksum(/* [out] */ Long& lastChecksum,
                      /* [out] */ Long& currentChecksum) override;

private:
    Integer mIsValid;      // 0: valid, others: invalid
    Long    mChecksum;
    Long    mExpires;
    struct timespec mLastModifiedTime;  // CLOCK_MONOTONIC
};

enum CFSO_Expires {
    CFSO_ExpireVALID = 0,
    CFSO_ExpireTime
};

// CFSO management vector
class CFSO_VECTOR {
public:
    CFSO_VECTOR();
    ~CFSO_VECTOR();

    int cfso_push(ComoFunctionSafetyObject* cfso);
    int cfso_del(unsigned int index);
    ComoFunctionSafetyObject* cfso_get(unsigned int index);
    int cfso_find(ComoFunctionSafetyObject* cfso);
};
```

### 10.11 CZMQUtils

**File**: `rpc/ZeroMQ/CZMQUtils.h`

```cpp
class COM_PUBLIC CZMQUtils {
public:
    // Context and socket management
    static void* CzmqGetContext();
    static void* CzmqGetPollitemsSocket(int idSocket);
    static void* CzmqGetSocket(void* context, const char* endpoint, int type);

    // Send/Receive
    static Integer CzmqRecvBuf(HANDLE& hChannel, Integer& eventCode,
                                 void* socket, void* buf, size_t bufSize, int flags);
    static Integer CzmqRecvMsg(HANDLE& hChannel, Integer& eventCode,
                                void* socket, zmq_msg_t& msg, int flags);
    static Integer CzmqSendBuf(HANDLE hChannel, Integer eventCode, void* socket,
                                const void* buf, size_t bufSize);

    // Socket management
    static int CzmqCloseSocketByName(const char* serverName);
    static int CzmqCloseSocket(void* zmqSocket);
    static EndpointSocket* CzmqFindSocket(std::string& endpoint);
    static void* CzmqSocketMonitor(const char* serverName);
    static void* CzmqPoll();

    // Proxy
    COM_PUBLIC static int CzmqProxy(void* context,
                                     const char* tcpEndpoint,
                                     const char* inprocEndpoint);

    // Socket type getters
    static int CzmqGetSockets(void* context, const char* endpoint);
    static void* CzmqGetRepSocket(void* context, const char* endpoint);
    static void* CzmqGetPubSocket(void* context, const char* endpoint);
    static void* CzmqGetSubSocket(void* context, const char* endpoint);

    // Configuration
    static int ZMQ_RCV_TIMEOUT;  // milliseconds
};

// ZeroMQ function codes
class ZmqFunCode {
public:
    enum : std::uint16_t {
        GetComponentMetadata = 0x0,
        Method_Invoke        = 0x0101U,
        Actor_IsPeerAlive    = 0x0102U,
        Object_Release       = 0x0103U,
        ReleasePeer          = 0x0104U,
        AddService           = 0x0201U,
        GetService           = 0x0202U,
        RemoveService        = 0x0203U,
        RuntimeMonitor       = 0x0301U,
        AnswerECode          = 0x1111U
    };
};

// Error codes
constexpr ECode E_ZMQ_FUN_CODE_ERROR = MAKE_COMORT_ECODE(0, 0xE0U);
constexpr ECode ZMQ_BAD_REPLY_DATA   = MAKE_COMORT_ECODE(0, 0xE1U);
constexpr ECode ZMQ_BAD_PACKET       = MAKE_COMORT_ECODE(0, 0xE2U);
```

---

## 11. Error Codes

**File**: `comoerror.h`

### 11.1 ECode Layout

```
Bits:  [31] [30] [29-24        ] [23-16       ] [15-8        ] [7-0     ]
       S    C    Facility (6)  Namespace (8)  Reserved (8)  Code (8)
```

- **S**: Severity (0=Success, 1=Failure)
- **C**: Customer (0=COMO-defined, 1=Customer-defined)
- **Facility**: Module identifier
- **Namespace**: Sub-module identifier
- **Code**: Specific error code

### 11.2 Macros

```cpp
#define MAKE_ECODE(C, F, N, K)    ((0x1 << 31) | (C << 30) | (F << 16) | (N << 8) | K)
#define MAKE_SUCCESS(C, F, N, K)  ((C << 30) | (F << 16) | (N << 8) | K | 0x7FFFFFFF)
#define MAKE_COMORT_ECODE(N, K)   MAKE_ECODE(0, Facility_COMORT, (N & 0xFFFF), K)
#define MAKE_LIBC_ECODE_ERRNO(N)  MAKE_ECODE(0, Facility_LIBC, (N & 0xFFFF), errno)

#define SUCCEEDED(E) (!(E & 0x80000000))
#define FAILED(E)      (E & 0x80000000)
```

### 11.3 Standard Error Codes

```cpp
constexpr ECode NOERROR = 0x00000000;

// Exception codes
constexpr ECode E_FAILED_EXCEPTION                  = MAKE_COMORT_ECODE(0, 0x01);
constexpr ECode E_ILLEGAL_ARGUMENT_EXCEPTION        = MAKE_COMORT_ECODE(0, 0x02);
constexpr ECode E_COMPONENT_NOT_FOUND_EXCEPTION     = MAKE_COMORT_ECODE(0, 0x03);
constexpr ECode E_COMPONENT_UNLOAD_EXCEPTION        = MAKE_COMORT_ECODE(0, 0x04);
constexpr ECode E_COMPONENT_IO_EXCEPTION            = MAKE_COMORT_ECODE(0, 0x05);
constexpr ECode E_UNSUPPORTED_OPERATION_EXCEPTION   = MAKE_COMORT_ECODE(0, 0x06);
constexpr ECode E_NOT_FOUND_EXCEPTION               = MAKE_COMORT_ECODE(0, 0x07);
constexpr ECode E_RUNTIME_EXCEPTION                 = MAKE_COMORT_ECODE(0, 0x08);
constexpr ECode E_REMOTE_EXCEPTION                  = MAKE_COMORT_ECODE(0, 0x09);
constexpr ECode E_INTERFACE_NOT_FOUND_EXCEPTION     = MAKE_COMORT_ECODE(0, 0x0a);
constexpr ECode E_CLASS_NOT_FOUND_EXCEPTION         = MAKE_COMORT_ECODE(0, 0x0b);
constexpr ECode E_TYPE_MISMATCH_EXCEPTION           = MAKE_COMORT_ECODE(0, 0x0c);
constexpr ECode E_IOATTRIBUTE_MISMATCH_EXCEPTION    = MAKE_COMORT_ECODE(0, 0x0d);
constexpr ECode E_NOT_COMO_OBJECT_EXCEPTION         = MAKE_COMORT_ECODE(0, 0x0e);
constexpr ECode E_INVALID_SIGNATURE_EXCEPTION       = MAKE_COMORT_ECODE(0, 0x0f);
constexpr ECode E_TOO_MANY_CONNECTION_EXCEPTION    = MAKE_COMORT_ECODE(0, 0x10);
constexpr ECode E_CONST_NOT_FOUND_EXCEPTION         = MAKE_COMORT_ECODE(0, 0x11);

// System errors
constexpr ECode E_OUT_OF_MEMORY_ERROR              = MAKE_COMORT_ECODE(0, 0xf0);
```

### 11.4 ZeroMQ Error Codes

```cpp
constexpr ECode E_ZMQ_FUN_CODE_ERROR = MAKE_COMORT_ECODE(0, 0xE0U);
constexpr ECode ZMQ_BAD_REPLY_DATA   = MAKE_COMORT_ECODE(0, 0xE1U);
constexpr ECode ZMQ_BAD_PACKET       = MAKE_COMORT_ECODE(0, 0xE2U);
```

---

## Appendix A: Common Usage Patterns

### A.1 Creating a COMO Object

```cpp
#include <comoobjapi.h>
#include <comotypes.h>

using namespace como;

ECode CreateMyObject(IInterface** out) {
    return CoCreateObjectInstance(
        CID_MyComponent,      // CoclassID
        IID_IMyInterface,      // InterfaceID
        nullptr,               // Use boot class loader
        out);
}
```

### A.2 Using AutoPtr

```cpp
AutoPtr<IInterface> obj;
ECode ec = CoCreateObjectInstance(cid, iid, loader, &obj);
if (SUCCEEDED(ec)) {
    obj->AddRef();
    // Use obj...
} // Automatically released when AutoPtr goes out of scope
```

### A.3 Logging

```cpp
#include <comolog.h>

Logger_E("MyTag", "Error occurred: %d", errorCode);
Logger_D("MyTag", "Debug info: %s", debugStr);
```

### A.4 RPC Usage

```cpp
#include <comorpc.h>

AutoPtr<IInterfacePack> ipack;
ECode ec = CoMarshalInterface(myObject, RPC_TYPE_DEFAULT, &ipack);
// Send ipack over network...
AutoPtr<IInterface> remoteObj;
ec = CoUnmarshalInterface(ipack, RPC_TYPE_DEFAULT, &remoteObj);
```

---

*Document generated from COM_PUBLIC exports in como/runtime*
