//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

#include "ComoConfig.h"
#include "codegen/CodeGenerator.h"
#include "ast/Namespace.h"
#include "util/AutoPtr.h"
#include "util/File.h"
#include "util/Logger.h"
#include "util/StringBuilder.h"
#include "util/UUID.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <unistd.h>
#include <sys/stat.h>

namespace cdlc {

const char* CodeGenerator::TAG = "CodeGenerator";

CodeGenerator::CodeGenerator()
{
    mLicense =
            "//=========================================================================\n"
            "// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project\n"
            "//\n"
            "// Licensed under the Apache License, Version 2.0 (the \"License\");\n"
            "// you may not use this file except in compliance with the License.\n"
            "// You may obtain a copy of the License at\n"
            "//\n"
            "//      http://www.apache.org/licenses/LICENSE-2.0\n"
            "//\n"
            "// Unless required by applicable law or agreed to in writing, software\n"
            "// distributed under the License is distributed on an \"AS IS\" BASIS,\n"
            "// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.\n"
            "// See the License for the specific language governing permissions and\n"
            "// limitations under the License.\n"
            "//=========================================================================\n";
}

bool CodeGenerator::CheckDirectory()
{
    if (!mDirectory.StartsWith("/")) {
        char* cwd = getcwd(nullptr, 0);
        mDirectory = String::Format("%s/%s", cwd, mDirectory.string());
        free(cwd);
    }

    if (access(mDirectory.string(), R_OK | W_OK) == 0) {
        return true;
    }

    if (mkdir(mDirectory.string(), S_IRWXU | S_IRWXG | S_IRWXO) != 0) {
        Logger::E(TAG, "Create the \"%s\" directory failed.", mDirectory.string());
        return false;
    }

    return true;
}

void CodeGenerator::Generate()
{
    if (! CheckDirectory()) {
        return;
    }

    AutoPtr<Emitter> emitter;
    switch (mMode & Properties::BUILD_MODE_MASK) {
        case Properties::BUILD_MODE_CLIENT:
            emitter = new ClientModeEmitter(this);
            break;
        case Properties::BUILD_MODE_COMPONENT:
        case Properties::BUILD_MODE_DRAFTCODE:
        case Properties::BUILD_MODE_COMPONENT | Properties::BUILD_MODE_DRAFTCODE:
            emitter = new ComponentModeEmitter(this);
            break;
        case Properties::BUILD_MODE_RUNTIME:
            emitter = new RuntimeModeEmitter(this);
            break;
        default:
            Logger::E(TAG, "Code generation mode (-mode-client, -mode-component, -mode-draftcode or -mode-runtime) has not been designated.");
            return;
    }

    if (nullptr == emitter) {
        Logger::E(TAG, "Generate(), emitter is nullptr.");
        return;
    }

    emitter->Emit();

    if (nullptr != mFile) {
        mFile->Flush();
        mFile->Close();
        mFile = nullptr;
    }

    if (nullptr != mFile_h) {
        mFile_h->Close();
        mFile_h = nullptr;
    }
}

//=============================================================================

void CodeGenerator::ComponentModeEmitter::Emit()
{
    if (mOwner->mMode & Properties::BUILD_MODE_DRAFTCODE) {
        EmitCoclasses();
        return;
    }

    EmitConstantsAndTypes();
    if (mOwner->mMode & Properties::CODEGEN_SPLIT) {
        EmitInterfaceDeclarationsSplitly();
    }
    EmitCoclasses();
    EmitComponentCpp();
    EmitMetadataWrapper();
}

void CodeGenerator::ComponentModeEmitter::EmitConstantsAndTypes()
{
    String path = String::Format("%s/%s.h", mOwner->mDirectory.string(), mComponent->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile_h) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile_h->Write(str.string(), str.GetLength());
    }

    como::MetaComponent* mc = mComponent;

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    String defMacro = String::Format("__%s_H_GEN__", mc->mName).ToUpperCase();
    builder.AppendFormat("#ifndef %s\n", defMacro.string());
    builder.AppendFormat("#define %s\n", defMacro.string());
    builder.Append("\n");
    builder.Append("#include <comotypes.h>\n");
    builder.Append("#include <comointfs.h>\n");
    builder.Append("#include <comosp.h>\n");
    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");
    builder.AppendFormat("COM_PUBLIC extern const ComponentID CID_%s;\n", mc->mName);
    builder.Append("\n");

    builder.Append(EmitConstantsAndTypeForwardDeclarationsRecursively(mc->mGlobalNamespace));

    builder.Append(EmitConstantsAndTypeDeclarationsRecursively(mc->mGlobalNamespace));

    /**
     * Every component brings its own of these two, and every one of them is
     * about its own component object: they are not for anyone else to link
     * to. Left visible, the first component loaded is the one whose counting
     * every later component gets - the loader would then be told a component
     * can be let go of while an object of it is still held, and the object
     * would be left standing on a library that is no longer there.
     */
    builder.Append("extern __attribute__((visibility(\"hidden\"))) "
                                        "void AddComponentRefCount();\n");
    builder.Append("extern __attribute__((visibility(\"hidden\"))) "
                                        "void ReleaseComponentRefCount();\n");
    builder.Append("\n");
    builder.AppendFormat("#endif // %s\n", defMacro.string());

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

void CodeGenerator::ComponentModeEmitter::EmitCoclasses()
{
    como::MetaComponent* mc = mComponent;
    for (int i = 0;  i < mc->mCoclassNumber;  i++) {
        EmitCoclass(mc->mCoclasses[i]);
    }
}

void CodeGenerator::ComponentModeEmitter::EmitCoclass(
    /* [in] */ como::MetaCoclass* mk)
{
    EmitCoclassHeader(mk);
    EmitCoclassCpp(mk);
}

void CodeGenerator::ComponentModeEmitter::EmitCoclassHeader(
    /* [in] */ como::MetaCoclass* mk)
{
    if (mOwner->mMode & Properties::BUILD_MODE_DRAFTCODE) {
        String path = String::Format("%s/%s_%s.h", mOwner->mDirectory.string(),
                CanonicalizeNamespace(mk->mNamespace).Replace("::","_").string(),
                mk->mName);
        File file(path, File::WRITE);

        StringBuilder builder;

        builder.Append(mOwner->mLicense);
        builder.Append("\n");
        String defMacro = EmitDefineMacro(String::Format("%s%s_H",
                ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
                mk->mName));
        builder.AppendFormat("#ifndef %s\n", defMacro.string());
        builder.AppendFormat("#define %s\n", defMacro.string());
        builder.Append("\n");

        builder.Append("#include <comoapi.h>\n");
        builder.Append("#include <comoclsobj.h>\n");
        builder.Append("#include \"_cdlc_generated_all.h\"\n");
        builder.Append("\n");

        builder.Append("using namespace como;\n");
        builder.Append("\n");

        builder.Append(EmitNamespaceBegin(mk->mNamespace));

        builder.AppendFormat("Coclass(%s)\n", mk->mName);
        builder.Append(Properties::INDENT).Append(", public Object\n");

        como::MetaInterface* mi;
        for (int i = 0;  i < mk->mInterfaceNumber;  i++) {
            mi = InterfaceAt(mk->mInterfaceIndexes[i]);
            if ((nullptr == mi) || String(mi->mName).Equals("IClassObject")) {
                continue;
            }

            builder.Append(Properties::INDENT).AppendFormat(", public %s\n", mi->mName);
        }
        builder.Append("{\n"
                       "public:\n");
        builder.Append(Properties::INDENT).AppendFormat("%s();\n\n", mk->mName);
        builder.Append(Properties::INDENT).AppendFormat("~%s();\n\n", mk->mName);
        builder.Append(Properties::INDENT).AppendFormat("COMO_INTERFACE_DECL();\n\n");

        for (int i = 0;  i < mk->mInterfaceNumber;  i++) {
            mi = InterfaceAt(mk->mInterfaceIndexes[i]);
            if ((nullptr == mi) || String(mi->mName).Equals("IClassObject")) {
                continue;
            }

            for (int j = 0;  j < mi->mMethodNumber;  j++) {
                como::MetaMethod* mm = mi->mMethods[j];
                if (mm->mProperties & METHOD_DELETED) {
                    continue;
                }

                builder.Append(Properties::INDENT).AppendFormat("// Signature: %s\n", mm->mSignature);
                builder.Append(Properties::INDENT).AppendFormat("ECode %s(", mm->mName);
                for (int k = 0;  k < mm->mParameterNumber;  k++) {
                    builder.Append("\n");
                    builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("%s",
                            EmitParameter(mm->mParameters[k]).string());
                    if (k != mm->mParameterNumber - 1) {
                        builder.Append(",");
                    }
                }
                builder.Append(");\n");

                if (j != mi->mMethodNumber - 1) {
                    builder.Append("\n");
                }
            }
        }
        builder.Append("};\n");
        builder.Append("\n");
        builder.Append(EmitNamespaceEnd(mk->mNamespace));

        builder.Append("\n");
        builder.AppendFormat("#endif // %s\n", defMacro.string());

        String data = builder.ToString();
        file.Write(data.string(), data.GetLength());
        file.Flush();
        file.Close();
        return;
    } // if (mOwner->mMode & Properties::BUILD_MODE_DRAFTCODE)

    String path = String::Format("%s/%s_%s.h", mOwner->mDirectory.string(),
            ConcatString("_", CanonicalizeNamespace(mk->mNamespace)).Replace("::","_").string(),
            mk->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile_h) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile_h->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    String defMacro = EmitDefineMacro(String::Format("%s%s_H_GEN",
            ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
            mk->mName));
    builder.AppendFormat("#ifndef %s\n", defMacro.string());
    builder.AppendFormat("#define %s\n", defMacro.string());
    builder.Append("\n");
    builder.AppendFormat("#include \"%s.h\"\n", mComponent->mName);

    // if function safety Coclass, include ComoFunctionSafetyObject.h
    if (! String(mk->mFuncSafetySetting).IsEmpty()) {
        builder.Append("#ifdef COMO_FUNCTION_SAFETY\n"
                       "#include \"ComoFunctionSafetyObject.h\"\n"
                       "#endif\n");
    }

    std::set<String, StringCompareFunc> includes;

    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    int fromIndex = ((nullptr != mi) && String(mi->mName).Equals("IClassObject")) ? 2 : 0;

    for (int i = fromIndex;  (nullptr != mi) && (i < mi->mMethodNumber);  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        if ((mm->mProperties & METHOD_DELETED) ||
                        (! (mk->mProperties & COCLASS_CONSTRUCTOR_DEFAULT) &&
                            (mk->mProperties & COCLASS_CONSTRUCTOR_DELETED))) {
            continue;
        }
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            como::MetaParameter* mp = mm->mParameters[j];
            como::MetaType* mt = mComponent->mTypes[mp->mTypeIndex];
            while (mt->mKind == como::TypeKind::Array) {
                mt = mComponent->mTypes[mt->mIndex];
            }
            if (mt->mKind == como::TypeKind::Interface) {
                como::MetaInterface* mmi = mComponent->mInterfaces[mt->mIndex];
                if (mmi->mOuterInterfaceIndex != -1) {
                    while (mmi->mOuterInterfaceIndex != -1) {
                        mmi = mComponent->mInterfaces[mmi->mOuterInterfaceIndex];
                    }
                    String include = String::Format("#include \"%s%s.h\"\n",
                            ConcatString(CanonicalizeNamespace(mmi->mNamespace), ".").Replace("::", ".").string(),
                            mmi->mName);
                    includes.insert(include);
                }
            }
        }
    }

    for (String include : includes) {
        builder.Append(include);
    }

    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.Append(EmitNamespaceBegin(mk->mNamespace));
    builder.AppendFormat("COM_PUBLIC extern const CoclassID CID_%s;\n\n", mk->mName);
    builder.AppendFormat("COCLASS_ID(/*CID_%s*/%s)\n", mk->mName, UUID::Parse(mk->mUuid)->Dump().string());
    builder.AppendFormat("class _%s\n", mk->mName);

    // if function safety Coclass, it should inherit ComoFunctionSafetyObject
    if (! String(mk->mFuncSafetySetting).IsEmpty()) {
        builder.Append( "#ifdef COMO_FUNCTION_SAFETY\n"
                        "    : public ComoFunctionSafetyObject\n"
                        "#endif\n");
    }

    builder.Append("{\n");
    builder.Append("public:\n");
    builder.Append(Properties::INDENT).AppendFormat("_%s();\n", mk->mName);
    builder.Append("\n");
    builder.Append(Properties::INDENT).AppendFormat("virtual ~_%s();\n", mk->mName);
    builder.Append("\n");

    for (int i = fromIndex;  i < mi->mMethodNumber;  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        if ((mm->mProperties & METHOD_DELETED) ||
                ( (!(mk->mProperties & COCLASS_CONSTRUCTOR_DEFAULT)) &&
                             (mk->mProperties & COCLASS_CONSTRUCTOR_DELETED) )
                ) {
            continue;
        }
        builder.Append(Properties::INDENT).AppendFormat("// Signature: %s\n", mm->mSignature);
        builder.Append(Properties::INDENT).Append("static ECode New(\n");
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat(EmitParameter(mm->mParameters[j]));
            if (j != mm->mParameterNumber - 1) {
                builder.Append(",\n");
            }
        }
        builder.Append(");\n");
        if (i != mi->mMethodNumber - 1) {
            builder.Append("\n");
        }
    }
    builder.Append("};\n");
    builder.Append("\n");
    builder.Append(EmitNamespaceEnd(mk->mNamespace));

    builder.Append("\n");
    builder.AppendFormat("#endif // %s\n", defMacro.string());

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

void CodeGenerator::ComponentModeEmitter::EmitCoclassCpp(
    /* [in] */ como::MetaCoclass* mk)
{
    if (mOwner->mMode & Properties::BUILD_MODE_DRAFTCODE) {
        String path = String::Format("%s/%s_%s.cpp", mOwner->mDirectory.string(),
                CanonicalizeNamespace(mk->mNamespace).Replace("::", "_").string(),
                mk->mName);
        File file(path, File::WRITE);

        StringBuilder builder;

        builder.Append(mOwner->mLicense);
        builder.Append("\n");

        String path_h = String::Format("%s.h", mk->mName);
        builder.AppendFormat("#include \"%s\"\n", path_h.string());
        builder.Append("\n");

        builder.Append("using namespace como;\n");
        builder.Append("\n");

        builder.Append(EmitNamespaceBegin(mk->mNamespace));

        builder.AppendFormat("COMO_INTERFACE_IMPL_%d(%s, Object", mk->mInterfaceNumber - 1, mk->mName);
        como::MetaInterface* mi;
        for (int i = 0;  i < mk->mInterfaceNumber;  i++) {
            mi = InterfaceAt(mk->mInterfaceIndexes[i]);
            if ((nullptr == mi) || String(mi->mName).Equals("IClassObject")) {
                continue;
            }

            builder.AppendFormat(", %s", mi->mName);
        }
        builder.Append(");\n\n");

        for (int i = 0;  i < mk->mInterfaceNumber;  i++) {
            mi = InterfaceAt(mk->mInterfaceIndexes[i]);
            if ((nullptr == mi) || String(mi->mName).Equals("IClassObject")) {
                continue;
            }

            for (int j = 0;  j < mi->mMethodNumber;  j++) {
                como::MetaMethod* mm = mi->mMethods[j];
                if (mm->mProperties & METHOD_DELETED) {
                    continue;
                }

                builder.AppendFormat("ECode %s::%s(", mi->mName, mm->mName);
                for (int k = 0;  k < mm->mParameterNumber;  k++) {
                    builder.Append("\n");
                    builder.Append(Properties::INDENT).AppendFormat("%s",
                                    EmitParameter(mm->mParameters[k]).string());
                    if (k != mm->mParameterNumber - 1) {
                        builder.Append(",");
                    }
                }
                builder.Append(")\n"
                               "{\n"
                               "    return NOERROR;\n"
                               "}\n\n");
            }
        }

        builder.Append(EmitNamespaceEnd(mk->mNamespace));

        builder.Append("\n");

        String data = builder.ToString();
        file.Write(data.string(), data.GetLength());
        file.Flush();
        file.Close();
        return;
    } // if (mOwner->mMode & Properties::BUILD_MODE_DRAFTCODE)

    String path = String::Format("%s/%s_%s.cpp", mOwner->mDirectory.string(),
            ConcatString("_", CanonicalizeNamespace(mk->mNamespace)).Replace("::", "_").string(),
            mk->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    builder.Append("#include <cstdlib>\n");
    builder.AppendFormat("#include \"%s.h\"\n", mk->mName);
    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    if ((nullptr != mi) && (! String(mi->mName).Equals("IClassObject")) &&
                                  (mOwner->mMode & Properties::CODEGEN_SPLIT)) {
        String classObjectInterfaceHeader = String::Format("%s%s.h",
                ConcatString(CanonicalizeNamespace(mi->mNamespace), ".").Replace("::", ".").string(),
                mi->mName);
        builder.AppendFormat("#include \"%s\"\n", classObjectInterfaceHeader.string());
    }
    builder.Append("#include <comoapi.h>\n");
    builder.Append("#include <comoclsobj.h>\n");
    builder.Append("#include <comolock.h>\n");
    builder.Append("#include <ComoContext.h>\n");
    builder.Append("#include <new>\n");
    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.Append(EmitNamespaceBegin(mk->mNamespace));
    builder.Append(EmitCoclassObject(mk));
    builder.Append(EmitCoclassMethods(mk));
    builder.Append(EmitNamespaceEnd(mk->mNamespace));

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

String CodeGenerator::ComponentModeEmitter::EmitCoclassObject(
    /* [in] */ como::MetaCoclass* mk)
{
    StringBuilder builder;

    builder.AppendFormat("class %sClassObject\n", mk->mName);
    builder.Append(Properties::INDENT).Append(": public ClassObject\n");
    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    bool isIClassObject = (nullptr == mi) || String(mi->mName).Equals("IClassObject");
    if (! isIClassObject) {
        builder.Append(Properties::INDENT).AppendFormat(", public %s\n", mi->mName);
    }
    builder.Append("{\n");
    builder.Append("public:\n");
    builder.Append(Properties::INDENT).AppendFormat("%sClassObject();\n", mk->mName);
    builder.Append("\n");
    builder.Append(Properties::INDENT).AppendFormat("~%sClassObject();\n", mk->mName);
    builder.Append("\n");
    if (! isIClassObject) {
        builder.Append(Properties::INDENT).Append("COMO_INTERFACE_DECL();\n");
        builder.Append("\n");
    }
    bool hasConstructorWithArguments = false;
    int fromIndex = isIClassObject ? 2 : 0;
    for (int i = fromIndex;  i < mi->mMethodNumber;  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        if (mm->mParameterNumber == 2) {
            hasConstructorWithArguments = true;
        }
        builder.Append(Properties::INDENT).AppendFormat("ECode %s(\n", mm->mName);
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("%s",
                    EmitParameter(mm->mParameters[j]).string());
            if (j != mm->mParameterNumber - 1) {
                builder.Append(",\n");
            }
        }
        builder.Append(") override;\n");
        if (i != mi->mMethodNumber - 1) {
            builder.Append("\n");
        }
    }
    if ((! isIClassObject) && (! hasConstructorWithArguments)) {
        builder.Append("\n");
        builder.Append(Properties::INDENT).Append("ECode CreateObject(\n");
        builder.Append(Properties::INDENT + Properties::INDENT).Append("/* [in] */ const InterfaceID& iid,\n");
        builder.Append(Properties::INDENT + Properties::INDENT).Append("/* [out] */ IInterface** object) override;\n");
    }
    builder.Append("};\n");
    builder.Append("\n");
    builder.AppendFormat("static %sClassObject* s%sClassObject = nullptr;\n", mk->mName, mk->mName);
    builder.AppendFormat("static Spinlock& Get%sClassObjectLock()\n"
                         "{\n"
                         "    static Spinlock s%sClassObjectLock;\n"
                         "    return s%sClassObjectLock;\n"
                         "}\n", mk->mName, mk->mName, mk->mName);
    builder.Append("\n");
    if (! isIClassObject) {
        builder.AppendFormat("COMO_INTERFACE_IMPL_1(%sClassObject, ClassObject, %s);\n",
                mk->mName, mi->mName);
        builder.Append("\n");
    }
    // A class object does not hold a reference on the component: it lives as
    // long as the component does (see Get%sClassObject()). What keeps the
    // component from being unloaded are the live objects it created, which
    // count on the component in _%s::_%s() and _%s::~_%s().
    builder.AppendFormat("%sClassObject::%sClassObject()\n"
                         "{\n"
                         "}\n", mk->mName, mk->mName);
    builder.Append("\n");
    builder.AppendFormat("%sClassObject::~%sClassObject()\n", mk->mName, mk->mName);
    builder.Append("{\n");
    builder.Append(Properties::INDENT).AppendFormat("Spinlock& lock = Get%sClassObjectLock();\n", mk->mName);
    builder.Append(Properties::INDENT).Append("lock.Lock();\n");
    builder.Append(Properties::INDENT).AppendFormat("s%sClassObject = nullptr;\n", mk->mName);
    builder.Append(Properties::INDENT).Append("lock.Unlock();\n");
    builder.Append("}\n");
    builder.Append("\n");
    if ((! isIClassObject) && (! hasConstructorWithArguments)) {
        builder.AppendFormat("ECode %sClassObject::CreateObject(\n", mk->mName);
        builder.Append(Properties::INDENT).Append("/* [in] */ const InterfaceID& iid,\n");
        builder.Append(Properties::INDENT).Append("/* [out] */ IInterface** object)\n");
        builder.Append("{\n");
        builder.Append(Properties::INDENT).Append("*object = nullptr;\n");
        builder.Append(Properties::INDENT).Append("return E_UNSUPPORTED_OPERATION_EXCEPTION;\n");
        builder.Append("}\n");
        builder.Append("\n");
    }
    for (int i = fromIndex;  i < mi->mMethodNumber;  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        builder.AppendFormat("ECode %sClassObject::%s(\n", mk->mName, mm->mName);
        for (int j = 0; j < mm->mParameterNumber; j++) {
            builder.Append(Properties::INDENT).AppendFormat("%s",
                    EmitParameter(mm->mParameters[j]).string());
            if (j != mm->mParameterNumber - 1) {
                builder.Append(",\n");
            }
        }
        builder.Append(")\n");
        builder.Append("{\n");
        builder.Append(Properties::INDENT).Append("VALIDATE_NOT_NULL(object);\n");
        builder.Append("\n");
        if ((mm->mProperties & METHOD_DELETED) ||
                           (!(mk->mProperties & COCLASS_CONSTRUCTOR_DEFAULT) &&
                           (mk->mProperties & COCLASS_CONSTRUCTOR_DELETED))) {
            builder.Append(Properties::INDENT).Append("*object = nullptr;\n");
            builder.Append(Properties::INDENT).Append("return E_UNSUPPORTED_OPERATION_EXCEPTION;\n");
        }
        else {
            builder.Append(Properties::INDENT).AppendFormat("void* addr;\n", mk->mName);

builder.Append("#ifdef COMO_FUNCTION_SAFETY\n");
builder.Append(Properties::INDENT).AppendFormat(
         "if ((iid.mCid != nullptr) && ((HANDLE)iid.mCid < 4096) && (ComoContext::gComoContext != nullptr)) {\n");
builder.Append(Properties::INDENT).AppendFormat("    if (ComoContext::gComoContext->funComoMalloc != nullptr) {\n");
builder.Append(Properties::INDENT).AppendFormat(
"        addr = ComoContext::gComoContext->funComoMalloc((Short)(HANDLE)iid.mCid - 1, sizeof(%s));\n",
mk->mName);
builder.Append(Properties::INDENT).AppendFormat("    }\n");
builder.Append(Properties::INDENT).AppendFormat("    else {\n");
builder.Append(Properties::INDENT).AppendFormat("        addr = calloc(sizeof(%s), 1);\n", mk->mName);
builder.Append(Properties::INDENT).AppendFormat("    }\n");
builder.Append(Properties::INDENT).AppendFormat("}\n");
builder.Append(Properties::INDENT).AppendFormat("else {\n");
builder.Append(Properties::INDENT).AppendFormat("    addr = calloc(sizeof(%s), 1);\n", mk->mName);
builder.Append(Properties::INDENT).AppendFormat("}\n");
builder.Append("#else\n");
builder.Append(Properties::INDENT).AppendFormat("addr = calloc(sizeof(%s), 1);\n", mk->mName);
builder.Append("#endif\n");

            builder.Append(Properties::INDENT).Append("if (addr == nullptr) {\n");
            builder.Append(Properties::INDENT + Properties::INDENT).Append("return E_OUT_OF_MEMORY_ERROR;\n");
            builder.Append(Properties::INDENT).Append("}\n");
            builder.Append(Properties::INDENT).AppendFormat("%s* _obj = new(addr) %s();\n", mk->mName, mk->mName);
            if (mm->mParameterNumber != 2 || !(mk->mProperties & COCLASS_CONSTRUCTOR_DEFAULT)) {
                builder.Append(Properties::INDENT).Append("ECode ec = _obj->Constructor(");
                for (int k = 0; k < mm->mParameterNumber - 2; k++) {
                    builder.Append(mm->mParameters[k]->mName);
                    if (k != mm->mParameterNumber - 3) {
                        builder.Append(", ");
                    }
                }
                builder.Append(");\n");
                builder.Append(Properties::INDENT).Append("if (FAILED(ec)) {\n");
                builder.Append(Properties::INDENT).Append("    delete _obj;\n");
                builder.Append(Properties::INDENT).Append("    return ec;\n");
                builder.Append(Properties::INDENT).Append("}\n");
            }
            builder.Append(Properties::INDENT).AppendFormat("_obj->AttachMetadata(mComponent, \"%s%s\");\n",
                    ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
                    mk->mName);
            builder.Append(Properties::INDENT).AppendFormat("*object = _obj->Probe(%s);\n",
                    mm->mParameters[mm->mParameterNumber - 2]->mName);

builder.AppendFormat(
"    if (*object) {\n"
"        _obj->SetObjSize(sizeof(%s));\n"
"#ifdef COMO_FUNCTION_SAFETY\n", mk->mName);

// if function safety Coclass and FuncSafetySetting has been set
if (! String(mk->mFuncSafetySetting).IsEmpty()) {
    builder.Append(
"        _obj->AfterConstruction();\n");
}

builder.Append(
"        if ((iid.mCid != nullptr) && ((HANDLE)iid.mCid < 4096) && (ComoContext::gComoContext != nullptr)) {\n"
"            if (ComoContext::gComoContext->freeMemInArea != nullptr) {\n"
"                _obj->SetFunFreeMem(ComoContext::gComoContext->freeMemInArea, (Short)(HANDLE)iid.mCid - 1);\n"
"            }\n"
"        }\n"
"#endif\n"
"    }\n");

builder.Append(
"#ifdef COMO_FUNCTION_SAFETY\n"
"    else {\n"
"        if ((iid.mCid != nullptr) && ((HANDLE)iid.mCid < 4096) && (ComoContext::gComoContext != nullptr)) {\n"
"            if (ComoContext::gComoContext->freeMemInArea != nullptr) {\n"
"                ComoContext::gComoContext->freeMemInArea((Short)(HANDLE)iid.mCid - 1, addr);\n"
"                return E_INTERFACE_NOT_FOUND_EXCEPTION;\n"
"            }\n"
"        }\n"
"        delete _obj;\n"
"        return E_INTERFACE_NOT_FOUND_EXCEPTION;\n"
"    }\n"
"#else\n"
"    else {\n"
"        delete _obj;\n"
"        return E_INTERFACE_NOT_FOUND_EXCEPTION; \n"
"    }\n"
"#endif\n");

            builder.Append(Properties::INDENT).Append("REFCOUNT_ADD(*object);\n");
            builder.Append(Properties::INDENT).Append("return NOERROR;\n");
        }
        builder.Append("}\n");
        builder.Append("\n");
    }

    builder.AppendFormat("ECode Get%sClassObject(AutoPtr<IClassObject>& classObject)\n", mk->mName);
    builder.Append("{\n");
    builder.Append(Properties::INDENT).AppendFormat("Spinlock& lock = Get%sClassObjectLock();\n", mk->mName);
    builder.Append("\n");
    builder.Append(Properties::INDENT).Append("lock.Lock();\n");
    builder.Append(Properties::INDENT).AppendFormat("if (s%sClassObject == nullptr) {\n", mk->mName);
    builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat(
            "s%sClassObject = new %sClassObject();\n", mk->mName, mk->mName);
    // The cache owns a reference on the class object, and never gives it back:
    // the class object of a coclass is created on demand and then lives as long
    // as the component does. Were it destroyed as soon as its strong count hits
    // 0, a thread reaching it through s%sClassObject could still AddRef() it in
    // that very moment, and would then hand out an object that is being
    // deleted by the thread which dropped the last reference.
    builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat(
            "s%sClassObject->AddRef();\n", mk->mName);
    builder.Append(Properties::INDENT).Append("}\n");
    builder.Append(Properties::INDENT).AppendFormat("classObject = (IClassObject*)s%sClassObject;\n",
            mk->mName);
    builder.Append(Properties::INDENT).Append("lock.Unlock();\n");
    builder.Append(Properties::INDENT).Append("return NOERROR;\n");
    builder.Append("}\n");
    builder.Append("\n");

    return builder.ToString();
}

String CodeGenerator::ComponentModeEmitter::EmitCoclassMethods(
    /* [in] */ como::MetaCoclass* mk)
{
    StringBuilder builder;

    builder.AppendFormat("_%s::_%s()\n", mk->mName, mk->mName);
    builder.Append("{\n");
    // A live object keeps the component from being unloaded: soCanUnload()
    // looks at the strong count of the component object, which is what
    // AddComponentRefCount() counts on. The class object this object was
    // created by needs no reference: it lives as long as the component does.
    builder.Append(Properties::INDENT).Append("AddComponentRefCount();\n");
    builder.Append("}\n");
    builder.Append("\n");
    builder.AppendFormat("_%s::~_%s()\n", mk->mName, mk->mName);
    builder.Append("{\n");
    builder.Append(Properties::INDENT).Append("ReleaseComponentRefCount();\n");
    builder.Append("}\n");
    builder.Append("\n");
    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    int fromIndex = ((nullptr != mi) && String(mi->mName).Equals("IClassObject")) ? 2 : 0;
    for (int i = fromIndex;  (nullptr != mi) && (i < mi->mMethodNumber);  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        if ((mm->mProperties & METHOD_DELETED) ||
                        ( (!(mk->mProperties & COCLASS_CONSTRUCTOR_DEFAULT)) &&
                          (mk->mProperties & COCLASS_CONSTRUCTOR_DELETED) )
                        ) {
            continue;
        }
        builder.AppendFormat("ECode _%s::New(\n", mk->mName);
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            builder.Append(Properties::INDENT).AppendFormat("%s",
                    EmitParameter(mm->mParameters[j]).string());
            if (j != mm->mParameterNumber - 1) {
                builder.Append(",\n");
            }
        }
        builder.Append(")\n");
        builder.Append("{\n");
        if (mm->mParameterNumber > 2) {
            builder.Append(Properties::INDENT).Append("AutoPtr<IClassObject> clsObject;\n");
            builder.Append(Properties::INDENT).AppendFormat(
                    "ECode ec = CoAcquireClassFactory(CID_%s, nullptr, clsObject);\n", mk->mName);
            builder.Append(Properties::INDENT).Append("if (FAILED(ec)) {\n");
            builder.Append(Properties::INDENT + Properties::INDENT).Append("return ec;\n");
            builder.Append(Properties::INDENT).Append("}\n");
            builder.Append(Properties::INDENT).AppendFormat("return %s::Probe(clsObject)->CreateObject(",
                    mi->mName);
            for (int j = 0;  j < mm->mParameterNumber;  j++) {
                builder.AppendFormat("%s", mm->mParameters[j]->mName);
                if (j != mm->mParameterNumber - 1) {
                    builder.Append(", ");
                }
            }
            builder.Append(");\n");
        }
        else {
            builder.Append(Properties::INDENT).AppendFormat("return CoCreateObjectInstance(CID_%s, %s, nullptr, %s);\n",
                    mk->mName, mm->mParameters[0]->mName, mm->mParameters[1]->mName);
        }
        builder.Append("};\n");
        builder.Append("\n");
    }

    return builder.ToString();
}

void CodeGenerator::ComponentModeEmitter::EmitComponentCpp()
{
    String path = String::Format("%s/%sPub.cpp", mOwner->mDirectory.string(), mComponent->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    builder.AppendFormat("#include \"%s.h\"\n", mComponent->mName);
    if (mOwner->mMode & Properties::CODEGEN_SPLIT) {
        for (int i = 0;  i < mComponent->mInterfaceNumber;  i++) {
            como::MetaInterface* mi = mComponent->mInterfaces[i];
            if ((mi->mProperties & TYPE_EXTERNAL) || (mi->mOuterInterfaceIndex != -1))  {
                continue;
            }
            builder.AppendFormat("#include \"%s%s.h\"\n",
                    ConcatString(CanonicalizeNamespace(mi->mNamespace), ".").Replace("::", ".").string(),
                    mi->mName);
        }
    }
    for (int i = 0;  i < mComponent->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mComponent->mCoclasses[i];
        builder.AppendFormat("#include \"_%s%s.h\"\n",
                ConcatString(CanonicalizeNamespace(mk->mNamespace), "_").Replace("::", "_").string(),
                mk->mName);
    }
    builder.Append("#include <comocomp.h>\n");
    builder.Append("#include <comoref.h>\n");
    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.Append(EmitComponentID());
    builder.Append("\n");
    builder.Append(EmitConstantsAndTypesRecursivelyInCpp(mComponent->mGlobalNamespace));
    builder.Append("\n");
    builder.Append(EmitClassObjectGetterArray());
    builder.Append("\n");
    builder.Append(EmitSoGetClassObject());
    builder.Append("\n");
    builder.Append(EmitComponentObject());

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

String CodeGenerator::ComponentModeEmitter::EmitClassObjectGetterArray()
{
    como::MetaComponent* mc = mComponent;
    if (0 == mc->mCoclassNumber) {
        return nullptr;
    }

    StringBuilder builder;

    builder.Append(EmitGetClassObjectFuncRecursively(mc->mGlobalNamespace));
    builder.Append("\n");
    builder.AppendFormat("static ClassObjectGetter co%sGetters[%d] = {\n", mc->mName, mc->mCoclassNumber);
    for (int i = 0;  i < mc->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mc->mCoclasses[i];
        builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("{%s, %sGet%sClassObject}",
                UUID::Parse(mk->mUuid)->ToString().string(),
                ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
                mk->mName);
        if (i != mc->mCoclassNumber - 1) {
            builder.Append(",\n");
        }
    }
    builder.Append("};\n");
    builder.Append("\n");
    builder.Append(EmitSoGetComoVersion());
    builder.Append("\n");
    builder.Append(EmitSoGetAllClassObjects());

    return builder.ToString();
}

String CodeGenerator::ComponentModeEmitter::EmitGetClassObjectFuncRecursively(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    if ((-1 == mn->mInterfaceWrappedIndex) && (mn->mCoclassNumber > 0)) {
        builder.Append(EmitNamespaceBegin(mn->mName));
        for (int i = 0;  i < mn->mCoclassNumber;  i++) {
            como::MetaCoclass* mk = mComponent->mCoclasses[mn->mCoclassIndexes[i]];
            builder.AppendFormat("extern ECode Get%sClassObject(AutoPtr<IClassObject>& classObject);\n", mk->mName);
        }
        builder.Append("\n");
        builder.Append(EmitNamespaceEnd(mn->mName));
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        builder.Append(EmitGetClassObjectFuncRecursively(mn->mNamespaces[i]));
    }

    return builder.ToString();
}

String CodeGenerator::ComponentModeEmitter::EmitSoGetComoVersion()
{
    StringBuilder builder;

    builder.AppendFormat("EXTERN_C COM_PUBLIC const char* soGetComoVersion()\n");
    builder.AppendFormat("{\n");
    builder.Append(Properties::INDENT).AppendFormat("return \"%s\";\n", como::szComoVersion);
    builder.Append("}\n");

    return builder.ToString();
}

String CodeGenerator::ComponentModeEmitter::EmitSoGetAllClassObjects()
{
    StringBuilder builder;

    builder.AppendFormat("EXTERN_C COM_PUBLIC ClassObjectGetter* soGetAllClassObjects(int* size)\n");
    builder.AppendFormat("{\n");
    builder.Append(Properties::INDENT).AppendFormat("*size = sizeof(co%sGetters) / sizeof(ClassObjectGetter);\n",
            mComponent->mName);
    builder.Append(Properties::INDENT).AppendFormat("return co%sGetters;\n", mComponent->mName);
    builder.Append("}\n");

    return builder.ToString();
}

String CodeGenerator::ComponentModeEmitter::EmitSoGetClassObject()
{
    StringBuilder builder;

    como::MetaComponent* mc = mComponent;

    builder.Append("EXTERN_C COM_PUBLIC ECode soGetClassObject(const CoclassID& cid, AutoPtr<IClassObject>& object)\n");
    builder.Append("{\n");
    for (int i = 0;  i < mc->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mc->mCoclasses[i];
        builder.Append(Properties::INDENT).AppendFormat("%sif (%sCID_%s == cid) {\n",
                (i == 0) ? "" : "else ",
                ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
                mk->mName);
        builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("return %sGet%sClassObject(object);\n",
                ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
                mk->mName);
        builder.Append(Properties::INDENT).Append("}\n");
    }
    builder.Append("\n");
    builder.Append(Properties::INDENT).Append("object = nullptr;\n");
    builder.Append(Properties::INDENT).Append("return NOERROR;\n");
    builder.Append("}\n");

    return builder.ToString();
}

String CodeGenerator::ComponentModeEmitter::EmitComponentObject()
{
    StringBuilder builder;

    como::MetaComponent* mc = mComponent;
    builder.AppendFormat("class C%s\n", mc->mName);
    builder.Append(Properties::INDENT).Append(": public LightRefBase\n");
    builder.Append("{\n");
    builder.Append("public:\n");
    builder.Append(Properties::INDENT).AppendFormat("C%s();\n", mc->mName);
    builder.Append("};\n");
    builder.Append("\n");
    builder.AppendFormat("C%s::C%s()\n", mc->mName, mc->mName);
    builder.Append("{\n");
    builder.Append(Properties::INDENT).Append("AddRef();\n");
    builder.Append("}\n");
    builder.Append("\n");
    builder.AppendFormat("static __attribute__ ((init_priority (200))) C%s sComponentObject;\n", mc->mName);
    builder.Append("\n");
    builder.Append("EXTERN_C COM_PUBLIC Boolean soCanUnload()\n");
    builder.Append("{\n");
    builder.Append(Properties::INDENT).Append("return sComponentObject.GetStrongCount() == 1;\n");
    builder.Append("}\n");
    builder.Append("\n");
    builder.Append("__attribute__((visibility(\"hidden\"))) void AddComponentRefCount()\n");
    builder.Append("{\n");
    builder.Append(Properties::INDENT).Append("sComponentObject.AddRef();\n");
    builder.Append("}\n");
    builder.Append("\n");

    builder.Append("#ifdef __GNUC__\n");
    builder.Append("#pragma GCC diagnostic push\n");
    builder.Append("#pragma GCC diagnostic ignored \"-Wfree-nonheap-object\"\n");
    builder.Append("#endif\n");

    builder.Append("__attribute__((visibility(\"hidden\"))) void ReleaseComponentRefCount()\n");
    builder.Append("{\n");
    builder.Append(Properties::INDENT).Append("if (sComponentObject.GetStrongCount() > 1)\n");
    builder.Append(Properties::INDENT).Append(Properties::INDENT).Append("sComponentObject.Release();\n");
    builder.Append("}\n");

    builder.Append("#ifdef __GNUC__\n");
    builder.Append("#pragma GCC diagnostic pop\n");
    builder.Append("#endif\n");

    return builder.ToString();
}

//=============================================================================

void CodeGenerator::ClientModeEmitter::Emit()
{
    EmitConstantsAndTypes();
    if (mOwner->mMode & Properties::CODEGEN_SPLIT) {
        EmitInterfaceDeclarationsSplitly();
        EmitCoclassDeclarationsSplitly();
    }
    EmitComponentCpp();
}

void CodeGenerator::ClientModeEmitter::EmitConstantsAndTypes()
{
    String path = String::Format("%s/%s.h", mOwner->mDirectory.string(), mComponent->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile_h) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile_h->Write(str.string(), str.GetLength());
    }

    if (nullptr != mOwner->mFile_h) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile_h->Write(str.string(), str.GetLength());
    }

    como::MetaComponent* mc = mComponent;

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    String defMacro = EmitDefineMacro(
            String::Format("%s_H_GEN", mc->mName));
    builder.AppendFormat("#ifndef %s\n", defMacro.string());
    builder.AppendFormat("#define %s\n", defMacro.string());
    builder.Append("\n");
    builder.Append("#include <comotypes.h>\n");
    builder.Append("#include <comointfs.h>\n");
    builder.Append("#include <comosp.h>\n");
    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.AppendFormat("COM_PUBLIC extern const ComponentID CID_%s;\n\n", mc->mName);

    builder.Append(EmitConstantsAndTypeForwardDeclarationsRecursively(mc->mGlobalNamespace));

    builder.Append(EmitConstantsAndTypeDeclarationsRecursively(mc->mGlobalNamespace));

    builder.AppendFormat("#endif // %s\n", defMacro.string());

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

String CodeGenerator::ClientModeEmitter::EmitConstantsAndTypeForwardDeclarationsRecursively(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    if (! (mOwner->mMode & Properties::CODEGEN_SPLIT)) {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
                 (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) +
                 (mn->mInterfaceNumber - mn->mExternalInterfaceNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitConstantsInHeader(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitEnumerationForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitInterfaceIDForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitInterfaceForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }
    else {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
                 (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) +
                 (mn->mInterfaceNumber - mn->mExternalInterfaceNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitConstantsInHeader(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitEnumerationForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitInterfaceForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        como::MetaNamespace* nmn = mn->mNamespaces[i];
        builder.Append(EmitConstantsAndTypeForwardDeclarationsRecursively(nmn));
    }

    return builder.ToString();
}

String CodeGenerator::ClientModeEmitter::EmitConstantsAndTypeDeclarationsRecursively(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    // If do not generate a splity C++ source file.
    if (! (mOwner->mMode & Properties::CODEGEN_SPLIT)) {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
                 (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) +
                 (mn->mInterfaceNumber - mn->mExternalInterfaceNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitEnumerationDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            infos = EmitInterfaceDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            infos = EmitCoclassDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }
    else {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
             (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitEnumerationDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        como::MetaNamespace* nmn = mn->mNamespaces[i];
        builder.Append(EmitConstantsAndTypeDeclarationsRecursively(nmn));
    }

    return builder.ToString();
}

String CodeGenerator::ClientModeEmitter::EmitCoclassDeclarations(
    /* [in] */ como::MetaNamespace* mn)
{
    if (mn->mCoclassNumber == 0) {
        return nullptr;
    }

    StringBuilder builder;

    for (int i = 0;  i < mn->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mComponent->mCoclasses[mn->mCoclassIndexes[i]];
        builder.Append(EmitCoclassDeclaration(mk));
        builder.Append("\n");
    }

    return builder.ToString();
}

String CodeGenerator::ClientModeEmitter::EmitCoclassDeclaration(
    /* [in] */ como::MetaCoclass* mk)
{
    StringBuilder builder;

    builder.AppendFormat("COM_PUBLIC extern const CoclassID CID_%s;\n", mk->mName);
    builder.Append("\n");
    builder.AppendFormat("COCLASS_ID(/*CID_%s*/%s)\n", mk->mName, UUID::Parse(mk->mUuid)->Dump().string());
    builder.AppendFormat("class %s\n", mk->mName);
    builder.Append("{\n");
    builder.Append("public:\n");
    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    int fromIndex = ((nullptr != mi) && String(mi->mName).Equals("IClassObject")) ? 2 : 0;
    for (int i = fromIndex;  (nullptr != mi) && (i < mi->mMethodNumber);  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        builder.Append(Properties::INDENT).Append("static ECode New(\n");
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("%s",
                    EmitParameter(mm->mParameters[j]).string());
            if (j != mm->mParameterNumber - 1) {
                builder.Append(",\n");
            }
        }
        builder.Append(");\n");
        if (i != mi->mMethodNumber - 1) {
            builder.Append("\n");
        }
    }
    builder.Append("};\n");

    return builder.ToString();
}

void CodeGenerator::ClientModeEmitter::EmitCoclassDeclarationsSplitly()
{
    como::MetaComponent* mc = mComponent;
    for (int i = 0;  i < mc->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mc->mCoclasses[i];
        EmitCoclassDeclarationSplitly(mk);
    }
}

void CodeGenerator::ClientModeEmitter::EmitCoclassDeclarationSplitly(
    /* [in] */ como::MetaCoclass* mk)
{
    String path = String::Format("%s/%s%s.h", mOwner->mDirectory.string(),
            ConcatString(CanonicalizeNamespace(mk->mNamespace), ".").Replace("::", ".").string(),
            mk->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile_h) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile_h->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    String defMacro = EmitDefineMacro(String::Format("%s%s_H_GEN",
            ConcatString(CanonicalizeNamespace(mk->mNamespace), "::").string(),
            mk->mName));
    builder.AppendFormat("#ifndef %s\n", defMacro.string());
    builder.AppendFormat("#define %s\n", defMacro.string());
    builder.Append("\n");
    builder.AppendFormat("#include \"%s.h\"\n", mComponent->mName);

    std::set<String, StringCompareFunc> includes;

    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    int fromIndex = ((nullptr != mi) && String(mi->mName).Equals("IClassObject")) ? 2 : 0;

    for (int i = fromIndex;  (nullptr != mi) && (i < mi->mMethodNumber);  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        if ((mm->mProperties & METHOD_DELETED) ||
                       ( (! (mk->mProperties & COCLASS_CONSTRUCTOR_DEFAULT)) &&
                         (mk->mProperties & COCLASS_CONSTRUCTOR_DELETED) )
                       ) {
            continue;
        }
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            como::MetaParameter* mp = mm->mParameters[j];
            como::MetaType* mt = mComponent->mTypes[mp->mTypeIndex];

            // It could be multiple arrays.
            while (mt->mKind == como::TypeKind::Array) {
                mt = mComponent->mTypes[mt->mIndex];
            }

            if (mt->mKind == como::TypeKind::Interface) {
                como::MetaInterface* mmi = mComponent->mInterfaces[mt->mIndex];
                if (mmi->mOuterInterfaceIndex != -1) {

                    // outer interface, go to the place that's not external
                    while (mmi->mOuterInterfaceIndex != -1) {
                        mmi = mComponent->mInterfaces[mmi->mOuterInterfaceIndex];
                    }

                    String include = String::Format("#include \"%s%s.h\"\n",
                            ConcatString(CanonicalizeNamespace(
                            mmi->mNamespace), ".").Replace("::", ".").string(),
                            mmi->mName);
                    includes.insert(include);
                }
            }
        }
    }

    for (String include : includes) {
        builder.Append(include);
    }

    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.Append(EmitNamespaceBegin(mk->mNamespace));
    builder.Append(EmitCoclassDeclaration(mk));
    builder.Append(EmitNamespaceEnd(mk->mNamespace));

    builder.Append("\n");
    builder.AppendFormat("#endif // %s\n", defMacro.string());

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

void CodeGenerator::ClientModeEmitter::EmitComponentCpp()
{
    String path = String::Format("%s/%s.cpp", mOwner->mDirectory.string(), mComponent->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile->Write(str.string(), str.GetLength());
    }

    como::MetaComponent* mc = mComponent;

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    builder.AppendFormat("#include \"%s.h\"\n", mc->mName);
    if (mOwner->mMode & Properties::CODEGEN_SPLIT) {
        for (int i = 0;  i < mc->mInterfaceNumber;  i++) {
            como::MetaInterface* mi = mc->mInterfaces[i];
            if ((mi->mProperties & TYPE_EXTERNAL) || (mi->mOuterInterfaceIndex != -1)) {
                continue;
            }
            String header = String::Format("%s%s.h",
                    ConcatString(CanonicalizeNamespace(mi->mNamespace), ".").Replace("::", ".").string(),
                    mi->mName);
            builder.AppendFormat("#include \"%s\"\n", header.string());
        }
        for (int i = 0;  i < mc->mCoclassNumber;  i++) {
            como::MetaCoclass* mk = mc->mCoclasses[i];
            String header = String::Format("%s%s.h",
                    ConcatString(CanonicalizeNamespace(mk->mNamespace), ".").Replace("::", ".").string(),
                    mk->mName);
            builder.AppendFormat("#include \"%s\"\n", header.string());
        }
    }
    builder.Append("\n");
    builder.Append("#include <comoapi.h>\n");
    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.Append(EmitComponentID());
    builder.Append("\n");

    builder.Append(EmitConstantsAndTypesRecursivelyInCpp(mComponent->mGlobalNamespace));

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

String CodeGenerator::ClientModeEmitter::EmitConstantsAndTypesRecursivelyInCpp(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    if (mn->mInterfaceWrappedIndex != -1) {
        StringBuilder sb;

        String interfaceIDInfos = EmitInterfaceIDsInCpp(mn);
        if (! interfaceIDInfos.IsEmpty()) {
            sb.Append(interfaceIDInfos);
        }
        String interfaceConstantInfos = EmitInterfaceConstantsInCpp(mn);
        if (! interfaceConstantInfos.IsEmpty()) {
            sb.Append(interfaceConstantInfos);
        }

        String contents = sb.ToString();
        if (! contents.IsEmpty()) {
            String nsStr(mn->mName);
            nsStr = nsStr.Substring(0, nsStr.LastIndexOf("::"));
            builder.Append(EmitNamespaceBegin(nsStr));
            builder.Append(contents);
            builder.Append(EmitNamespaceEnd(nsStr));
        }
    }
    else {
        StringBuilder sb;

        String constantInfos = EmitConstantsInCpp(mn);
        if (! constantInfos.IsEmpty()) {
            sb.Append(constantInfos);
        }
        String interfaceIDInfos = EmitInterfaceIDsInCpp(mn);
        if (! interfaceIDInfos.IsEmpty()) {
            sb.Append(interfaceIDInfos);
        }
        String interfaceConstantInfos = EmitInterfaceConstantsInCpp(mn);
        if (! interfaceConstantInfos.IsEmpty()) {
            sb.Append(interfaceConstantInfos);
        }
        String coclassIDInfos = EmitCoclassIDsInCpp(mn);
        if (! coclassIDInfos.IsEmpty()) {
            sb.Append(coclassIDInfos);
        }
        String coclassInfos = EmitCoclasses(mn);
        if (! coclassInfos.IsEmpty()) {
            sb.Append(coclassInfos);
        }

        String contents = sb.ToString();
        if (! contents.IsEmpty()) {
            builder.Append(EmitNamespaceBegin(mn->mName));
            builder.Append(contents);
            builder.Append(EmitNamespaceEnd(mn->mName));
        }
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        como::MetaNamespace* mnn = mn->mNamespaces[i];
        builder.Append(EmitConstantsAndTypesRecursivelyInCpp(mnn));
    }

    return builder.ToString();
}

String CodeGenerator::ClientModeEmitter::EmitCoclasses(
    /* [in] */ como::MetaNamespace* mn)
{
    if (0 == mn->mCoclassNumber) {
        return nullptr;
    }

    StringBuilder builder;

    for (int i = 0;  i < mn->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mComponent->mCoclasses[mn->mCoclassIndexes[i]];
        builder.Append(EmitCoclass(mk));
        builder.Append("\n");
    }

    return builder.ToString();
}

String CodeGenerator::ClientModeEmitter::EmitCoclass(
    /* [in] */ como::MetaCoclass* mk)
{
    StringBuilder builder;

    builder.AppendFormat("// %s\n", mk->mName);
    como::MetaInterface* mi = ClassObjectInterfaceOf(mk);
    int fromIndex = ((nullptr != mi) && String(mi->mName).Equals("IClassObject")) ? 2 : 0;
    for (int i = fromIndex;  (nullptr != mi) && (i < mi->mMethodNumber);  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        builder.AppendFormat("ECode %s::New(\n", mk->mName);
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            builder.Append(Properties::INDENT).AppendFormat("%s", EmitParameter(mm->mParameters[j]).string());
            if (j != mm->mParameterNumber - 1) {
                builder.Append(",\n");
            }
        }
        builder.Append(")\n");
        builder.Append("{\n");
        if (mm->mParameterNumber > 2) {
            builder.Append(Properties::INDENT).Append("AutoPtr<IClassObject> clsObject;\n");
            builder.Append(Properties::INDENT).AppendFormat("ECode ec = CoAcquireClassFactory(CID_%s, nullptr, clsObject);\n",
                    mk->mName);
            builder.Append(Properties::INDENT).Append("if (FAILED(ec)) {\n");
            builder.Append(Properties::INDENT + Properties::INDENT).Append("return ec;\n");
            builder.Append(Properties::INDENT).Append("}\n");
            builder.Append(Properties::INDENT).AppendFormat("return %s::Probe(clsObject)->CreateObject(", mi->mName);
            for (int j = 0;  j < mm->mParameterNumber;  j++) {
                builder.AppendFormat("%s", mm->mParameters[j]->mName);
                if (j != mm->mParameterNumber - 1) {
                    builder.Append(", ");
                }
            }
            builder.Append(");\n");
        }
        else {
            builder.Append(Properties::INDENT).AppendFormat("return CoCreateObjectInstance(CID_%s, %s, nullptr, %s);\n",
                    mk->mName, mm->mParameters[0]->mName, mm->mParameters[1]->mName);
        }
        builder.Append("}\n");
        builder.Append("\n");
    }

    return builder.ToString();
}

//=============================================================================

void CodeGenerator::RuntimeModeEmitter::Emit()
{
    EmitConstantsAndTypes();
    EmitUUIDs();
    EmitMetadataWrapper();
}

void CodeGenerator::RuntimeModeEmitter::EmitConstantsAndTypes()
{
    String path = String::Format("%s/_comointfs.h", mOwner->mDirectory.string());
    File file(path, File::WRITE);

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    builder.Append("#ifndef __COMO_COMORUNTIMEINTERFACES_H_GEN__\n");
    builder.Append("#define __COMO_COMORUNTIMEINTERFACES_H_GEN__\n");
    builder.Append("\n");
    builder.Append("#include \"comosp.h\"\n");
    builder.Append("\n");

    como::MetaComponent* mc = mComponent;

    builder.Append("namespace como {\n");
    builder.Append("\n");
    builder.AppendFormat("COM_PUBLIC extern const ComponentID CID_%s;\n", mc->mName);
    builder.Append("\n");
    builder.Append("} // namespace como\n");
    builder.Append("\n");

    builder.Append(EmitConstantsAndTypeForwardDeclarationsRecursively(mc->mGlobalNamespace));

    builder.Append(EmitConstantsAndTypeDeclarationsRecursively(mc->mGlobalNamespace));

    builder.Append("#endif // __COMO_COMORUNTIMEINTERFACES_H_GEN__\n");

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

void CodeGenerator::RuntimeModeEmitter::EmitUUIDs()
{
    String path = String::Format("%s/comouuids.cpp", mOwner->mDirectory.string());
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    builder.Append("#include <comotypes.h>\n");
    builder.Append("#include <comointfs.h>\n");
    builder.Append("\n");

    builder.Append(EmitConstantsAndTypesRecursivelyInCpp(mComponent->mGlobalNamespace));

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

//=============================================================================

como::MetaInterface* CodeGenerator::Emitter::InterfaceAt(
    /* [in] */ int index)
{
    if ((index < 0) || (index >= mComponent->mInterfaceNumber)) {
        Logger::V(TAG, "The interface index %d is not one of the %d interfaces"
                  " of the component \"%s\": what names it is left out.",
                  index, mComponent->mInterfaceNumber, mComponent->mName);
        return nullptr;
    }

    return mComponent->mInterfaces[index];
}

como::MetaInterface* CodeGenerator::Emitter::ClassObjectInterfaceOf(
    /* [in] */ como::MetaCoclass* mk)
{
    if (mk->mInterfaceNumber <= 0) {
        return nullptr;
    }

    return InterfaceAt(mk->mInterfaceIndexes[mk->mInterfaceNumber - 1]);
}

void CodeGenerator::Emitter::EmitInterfaceDeclarationsSplitly()
{
    como::MetaComponent* mc = mComponent;
    for (int i = 0;  i < mc->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = mc->mInterfaces[i];
        if ((mi->mProperties & TYPE_EXTERNAL) || mi->mOuterInterfaceIndex != -1) {
            continue;
        }
        EmitInterfaceDeclarationSplitly(mi);
    }
}

void CodeGenerator::Emitter::EmitInterfaceDeclarationSplitly(
    /* [in] */ como::MetaInterface* mi)
{
    String path = String::Format("%s/%s%s.h", mOwner->mDirectory.string(),
            ConcatString(CanonicalizeNamespace(mi->mNamespace), ".").Replace("::", ".").string(),
            mi->mName);
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile_h) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile_h->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");
    String defMacro = EmitDefineMacro(String::Format("%s%s_H_GEN",
            ConcatString(CanonicalizeNamespace(mi->mNamespace), "::").string(),
            mi->mName));
    builder.AppendFormat("#ifndef %s\n", defMacro.string());
    builder.AppendFormat("#define %s\n", defMacro.string());
    builder.Append("\n");
    builder.AppendFormat("#include \"%s.h\"\n", mComponent->mName);
    como::MetaInterface* base = mComponent->mInterfaces[mi->mBaseInterfaceIndex];
    if (!String(base->mName).Equals("IInterface")) {
        String baseFile = String::Format("%s%s.h",
                ConcatString(CanonicalizeNamespace(base->mNamespace), ".").Replace("::", ".").string(),
                base->mName);
        builder.AppendFormat("#include \"%s\"\n", baseFile.string());
    }

    builder.Append(EmitIncludeForUsingNestedInterface(mi));
    builder.Append("\n");
    builder.Append("using namespace como;\n");
    builder.Append("\n");

    builder.Append(EmitNamespaceBegin(mi->mNamespace));
    builder.AppendFormat("COM_PUBLIC extern const InterfaceID IID_%s;\n", mi->mName);
    builder.Append("\n");
    builder.Append(EmitInterfaceDeclaration(mi, ""));
    builder.Append(EmitNamespaceEnd(mi->mNamespace));
    builder.Append("\n");

    builder.AppendFormat("#endif // %s\n", defMacro.string());

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

String CodeGenerator::Emitter::EmitIncludeForUsingNestedInterface(
    /* [in] */ como::MetaInterface* mi)
{
    std::set<String, StringCompareFunc> includes;

    for (int i = 0;  i < mi->mNestedInterfaceNumber;  i++) {
        como::MetaInterface* nmi = InterfaceAt(mi->mNestedInterfaceIndexes[i]);
        if (nullptr == nmi) {
            continue;
        }
        includes.insert(EmitIncludeForUsingNestedInterface(nmi));
    }

    for (int i = 0;  i < mi->mMethodNumber;  i++) {
        como::MetaMethod* mm = mi->mMethods[i];
        for (int j = 0;  j < mm->mParameterNumber;  j++) {
            como::MetaParameter* mp = mm->mParameters[j];
            como::MetaType* mt = mComponent->mTypes[mp->mTypeIndex];
            while (mt->mKind == como::TypeKind::Array) {
                mt = mComponent->mTypes[mt->mIndex];
            }
            if (mt->mKind == como::TypeKind::Interface) {
                como::MetaInterface* mmi = mComponent->mInterfaces[mt->mIndex];
                if (mmi->mOuterInterfaceIndex != -1) {
                    while (mmi->mOuterInterfaceIndex != -1) {
                        mmi = mComponent->mInterfaces[mmi->mOuterInterfaceIndex];
                    }
                    String include = String::Format("#include \"%s%s.h\"\n",
                            ConcatString(CanonicalizeNamespace(mmi->mNamespace), ".").Replace("::", ".").string(),
                            mmi->mName);
                    includes.insert(include);
                }
            }
        }
    }

    StringBuilder builder;

    for (String include : includes) {
        builder.Append(include);
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitConstantsAndTypeForwardDeclarationsRecursively(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    if (! (mOwner->mMode & Properties::CODEGEN_SPLIT)) {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
                 (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) +
                 (mn->mInterfaceNumber - mn->mExternalInterfaceNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitConstantsInHeader(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitEnumerationForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitInterfaceIDForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitInterfaceForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }
    else {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
                 (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) +
                 (mn->mInterfaceNumber - mn->mExternalInterfaceNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitConstantsInHeader(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitEnumerationForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            infos = EmitInterfaceForwardDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
                sb.Append("\n");
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        como::MetaNamespace* nmn = mn->mNamespaces[i];
        builder.Append(EmitConstantsAndTypeForwardDeclarationsRecursively(nmn));
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitConstantsAndTypeDeclarationsRecursively(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    if (! (mOwner->mMode & Properties::CODEGEN_SPLIT)) {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
                 (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) +
                 (mn->mInterfaceNumber - mn->mExternalInterfaceNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitEnumerationDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            infos = EmitInterfaceDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }
    else {
        if (! ((mn->mInterfaceWrappedIndex != -1) || (mn->mConstantNumber +
             (mn->mEnumerationNumber - mn->mExternalEnumerationNumber) == 0))) {
            StringBuilder sb;

            String infos = EmitEnumerationDeclarations(mn);
            if (! infos.IsEmpty()) {
                sb.Append(infos);
            }

            String contents = sb.ToString();
            if (! contents.IsEmpty()) {
                builder.Append(EmitNamespaceBegin(mn->mName));
                builder.Append(contents);
                builder.Append(EmitNamespaceEnd(mn->mName));
                builder.Append("\n");
            }
        }
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        como::MetaNamespace* nmn = mn->mNamespaces[i];
        builder.Append(EmitConstantsAndTypeDeclarationsRecursively(nmn));
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitNamespaceBegin(
    /* [in] */ const String& nsStr)
{
    String ns = nsStr;

    if (ns.StartsWith(Namespace::GLOBAL_NAME)) {
        ns = ns.Substring(Namespace::GLOBAL_NAME.GetLength());
    }

    if (ns.IsEmpty()) {
        return nullptr;
    }

    StringBuilder builder;

    ns = ns + "::";
    int begin = 0;
    int index = ns.IndexOf("::");
    while (index != -1) {
        builder.AppendFormat("namespace %s {\n", ns.Substring(begin, index).string());
        begin = index + 2;
        index = ns.IndexOf("::", begin);
    }
    builder.Append("\n");

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitNamespaceEnd(
    /* [in] */ const String& nsStr)
{
    String ns = nsStr;

    if (ns.StartsWith(Namespace::GLOBAL_NAME)) {
        ns = ns.Substring(Namespace::GLOBAL_NAME.GetLength());
    }

    if (ns.IsEmpty()) {
        return nullptr;
    }

    StringBuilder builder;

    ns = "::" + ns;
    int end = ns.GetLength();
    int index = ns.LastIndexOf("::");
    while (index != -1) {
        builder.AppendFormat("} // namespace %s\n", ns.Substring(index + 2, end).string());
        end = index;
        index = ns.LastIndexOf("::", end - 1);
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitConstantsInHeader(
    /* [in] */ como::MetaNamespace* mn)
{
    if (mn->mConstantNumber == 0) {
        return nullptr;
    }

    StringBuilder builder;

    for (int i = 0;  i < mn->mConstantNumber;  i++) {
        como::MetaConstant* mc = mComponent->mConstants[mn->mConstantIndexes[i]];
        builder.Append(EmitConstantForHeader(mc));
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitConstantForHeader(
    /* [in] */ como::MetaConstant* mc)
{
    StringBuilder builder;

    como::MetaType* mt = mComponent->mTypes[mc->mTypeIndex];
    if ((mt->mKind == como::TypeKind::String) || (mt->mKind == como::TypeKind::Float) ||
                                                (mt->mKind == como::TypeKind::Double)) {
        builder.AppendFormat("extern const %s %s;\n",
                             EmitType(mt, MODE_VARIABLE).string(), mc->mName);
    }
    else {
        builder.AppendFormat("constexpr %s %s = %s;\n",
                             EmitType(mt, MODE_VARIABLE).string(),
                             mc->mName, EmitValue(mt, &mc->mValue).string());
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitEnumerationForwardDeclarations(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    for (int i = 0;  i < mn->mEnumerationNumber;  i++) {
        como::MetaEnumeration* me = mComponent->mEnumerations[mn->mEnumerationIndexes[i]];
        if (me->mProperties & TYPE_EXTERNAL) {
            continue;
        }
        builder.AppendFormat("enum class %s;\n", me->mName);
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitEnumerationDeclarations(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    for (int i = 0;  i < mn->mEnumerationNumber;  i++) {
        como::MetaEnumeration* me = mComponent->mEnumerations[mn->mEnumerationIndexes[i]];
        if (me->mProperties & TYPE_EXTERNAL) {
            continue;
        }
        builder.Append(EmitEnumerationDeclaration(me));
        builder.Append("\n");
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitEnumerationDeclaration(
    /* [in] */ como::MetaEnumeration* me)
{
    StringBuilder builder;

    builder.AppendFormat("enum class %s\n{\n", me->mName);
    int value = 0;
    for (int i = 0;  i < me->mEnumeratorNumber;  i++, value++) {
        como::MetaEnumerator* mr = me->mEnumerators[i];
        builder.Append(Properties::INDENT).Append(mr->mName);
        if (mr->mValue != value) {
            builder.AppendFormat(" = %d", mr->mValue);
            value = mr->mValue;
        }
        builder.Append(",\n");
    }
    builder.Append("};\n");

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceIDForwardDeclarations(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    for (int i = 0;  i < mn->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = InterfaceAt(mn->mInterfaceIndexes[i]);
        if ((nullptr == mi) || (mi->mProperties & TYPE_EXTERNAL)) {
            continue;
        }
        builder.AppendFormat("COM_PUBLIC extern const InterfaceID IID_%s;\n", mi->mName);
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceForwardDeclarations(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    for (int i = 0;  i < mn->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = InterfaceAt(mn->mInterfaceIndexes[i]);
        if ((nullptr == mi) || (mi->mProperties & TYPE_EXTERNAL)) {
            continue;
        }
        builder.AppendFormat("interface %s;\n", mi->mName);
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceDeclarations(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    for (int i = 0;  i < mn->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = InterfaceAt(mn->mInterfaceIndexes[i]);
        if ((nullptr == mi) || (mi->mProperties & TYPE_EXTERNAL)) {
            continue;
        }
        builder.Append(EmitInterfaceDeclaration(mi, ""));
        builder.Append("\n");
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceDeclaration(
    /* [in] */ como::MetaInterface* mi,
    /* [in] */ const String& prefix)
{
    StringBuilder builder;

    builder.Append(prefix).AppendFormat("INTERFACE_ID(%s)\n",
                                        UUID::Parse(mi->mUuid)->Dump().string());
    builder.Append(prefix).AppendFormat("interface %s\n", mi->mName);
    builder.Append(prefix + Properties::INDENT).AppendFormat(": public %s\n",
                        mComponent->mInterfaces[mi->mBaseInterfaceIndex]->mName);
    builder.Append(prefix).Append("{\n");
    for (int i = 0;  i < mi->mNestedInterfaceNumber;  i++) {
        como::MetaInterface* nmi = InterfaceAt(mi->mNestedInterfaceIndexes[i]);
        if (nullptr == nmi) {
            continue;
        }
        builder.Append(prefix + Properties::INDENT).AppendFormat("static const InterfaceID IID_%s;\n\n", nmi->mName);
        builder.Append(EmitInterfaceDeclaration(nmi, prefix + Properties::INDENT));
    }
    builder.Append(prefix + Properties::INDENT).Append("using IInterface::Probe;\n");
    builder.Append(prefix + Properties::INDENT).Append("using IInterface::GetInterfaceID;\n\n");
    builder.Append(prefix + Properties::INDENT).AppendFormat("inline static %s* Probe(\n", mi->mName);
    builder.Append(prefix + Properties::INDENT + Properties::INDENT).Append("/* [in] */ IInterface* object)\n");
    builder.Append(prefix + Properties::INDENT).Append("{\n");
    builder.Append(prefix + Properties::INDENT + Properties::INDENT).Append("if (object == nullptr) {\n");
    builder.Append(prefix + Properties::INDENT + Properties::INDENT + Properties::INDENT).Append("return nullptr;\n");
    builder.Append(prefix + Properties::INDENT + Properties::INDENT).Append("}\n");
    builder.Append(prefix + Properties::INDENT + Properties::INDENT).AppendFormat("return (%s*)object->Probe(IID_%s);\n", mi->mName, mi->mName);
    builder.Append(prefix + Properties::INDENT).Append("}\n");
    builder.Append("\n");
    builder.Append(prefix + Properties::INDENT).Append("inline static const InterfaceID& GetInterfaceID()\n");
    builder.Append(prefix + Properties::INDENT).Append("{\n");
    builder.Append(prefix + Properties::INDENT + Properties::INDENT).AppendFormat("return IID_%s;\n", mi->mName);
    builder.Append(prefix + Properties::INDENT).Append("}\n");
    builder.Append("\n");

    for (int i = 0;  i < mi->mConstantNumber;  i++) {
        builder.Append(EmitInterfaceConstant(mi->mConstants[i], prefix + Properties::INDENT));
    }
    if (mi->mConstantNumber > 0 && mi->mMethodNumber > 0) {
        builder.Append("\n");
    }
    for (int i = 0;  i < mi->mMethodNumber;  i++) {
        builder.Append(EmitInterfaceMethod(mi->mMethods[i], prefix + Properties::INDENT));
        if (i != mi->mMethodNumber - 1) {
            builder.Append("\n");
        }
    }
    builder.Append(prefix).Append("};\n");

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceConstant(
    /* [in] */ como::MetaConstant* mc,
    /* [in] */ const String& prefix)
{
    StringBuilder builder;

    como::MetaType* mt = mComponent->mTypes[mc->mTypeIndex];
    if ((mt->mKind == como::TypeKind::String) || (mt->mKind == como::TypeKind::Float) ||
                                                (mt->mKind == como::TypeKind::Double)) {
        builder.Append(prefix).AppendFormat("static const %s %s;\n",
                                            EmitType(mt, MODE_VARIABLE).string(),
                                            mc->mName);
    }
    else {
        builder.Append(prefix).AppendFormat("static constexpr %s %s = %s;\n",
                                            EmitType(mt, MODE_VARIABLE).string(),
                                            mc->mName, EmitValue(mt, &mc->mValue).string());
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceMethod(
    /* [in] */ como::MetaMethod* mm,
    /* [in] */ const String& prefix)
{
    StringBuilder builder;

    builder.Append(prefix).AppendFormat("// Signature: %s\n", mm->mSignature);
    builder.Append(prefix).AppendFormat("virtual como::ECode %s(", mm->mName);
    for (int i = 0;  i < mm->mParameterNumber;  i++) {
        builder.Append("\n");
        builder.Append(prefix + Properties::INDENT).AppendFormat("%s",
                EmitParameter(mm->mParameters[i]).string());
        if (i != mm->mParameterNumber - 1) {
            builder.Append(",");
        }
    }
    builder.Append(") = 0;\n");

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitParameter(
    /* [in] */ como::MetaParameter* mp)
{
    StringBuilder builder;

    if (mp->mProperties & PARAMETER_IN) {
        if (mp->mProperties & PARAMETER_OUT) {
            builder.Append("/* [in, out] */ ");
        }
        else {
            builder.Append("/* [in] */ ");
        }
    }
    else if (mp->mProperties & PARAMETER_OUT) {
        if (mp->mProperties & PARAMETER_CALLEE) {
            builder.Append("/* [out, callee] */ ");
        }
        else {
            builder.Append("/* [out] */ ");
        }
    }
    como::MetaType* mt = mComponent->mTypes[mp->mTypeIndex];
    builder.AppendFormat("%s %s", EmitType(mt, mp->mProperties).string(), mp->mName);
    if (mp->mProperties & PARAMETER_VALUE_DEFAULT) {
        como::MetaValue* value = reinterpret_cast<como::MetaValue*>(ALIGN((uintptr_t)mp + sizeof(como::MetaParameter)));
        builder.AppendFormat(" = %s", EmitValue(mt, value).string());
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitType(
    /* [in] */ como::MetaType* mt,
    /* [in] */ int mode)
{
    unsigned char properties = mt->mProperties;

    StringBuilder builder;

    switch (mt->mKind) {
        case como::TypeKind::Char:
            builder.Append("Char");
            break;
        case como::TypeKind::Byte:
            builder.Append("Byte");
            break;
        case como::TypeKind::Short:
            builder.Append("Short");
            break;
        case como::TypeKind::Integer:
            builder.Append("Integer");
            break;
        case como::TypeKind::Long:
            builder.Append("Long");
            break;
        case como::TypeKind::Float:
            builder.Append("Float");
            break;
        case como::TypeKind::Double:
            builder.Append("Double");
            break;
        case como::TypeKind::Boolean:
            builder.Append("Boolean");
            break;
        case como::TypeKind::String:
            if (mode == MODE_PARAMETER_IN) {
                builder.Append("const String&");
            }
            else {
                builder.Append("String");
            }
            break;
        case como::TypeKind::CoclassID:
            if (mode == MODE_PARAMETER_IN) {
                builder.Append("const CoclassID&");
            }
            else {
                builder.Append("CoclassID");
            }
            break;
        case como::TypeKind::ComponentID:
            if (mode == MODE_PARAMETER_IN) {
                builder.Append("const ComponentID&");
            }
            else {
                builder.Append("ComponentID");
            }
            break;
        case como::TypeKind::InterfaceID:
            if (mode == MODE_PARAMETER_IN) {
                builder.Append("const InterfaceID&");
            }
            else {
                builder.Append("InterfaceID");
            }
            break;
        case como::TypeKind::HANDLE:
            builder.Append("HANDLE");
            break;
        case como::TypeKind::ECode:
            builder.Append("ECode");
            break;
        case como::TypeKind::Enum: {
            builder.AppendFormat("%s%s",
                    ConcatString(CanonicalizeNamespace(
                            mComponent->mEnumerations[mt->mIndex]->mNamespace), "::").string(),
                    mComponent->mEnumerations[mt->mIndex]->mName);
            break;
        }
        case como::TypeKind::Array: {
            como::MetaType* emt = mComponent->mTypes[mt->mIndex];
            if (mode == MODE_PARAMETER_IN) {
                if ((properties & TYPE_NUMBER_MASK) == 0) {
                    builder.AppendFormat("const Array<%s>&",
                            EmitType(emt, MODE_VARIABLE).string());
                }
                else {
                    builder.AppendFormat("const Array<%s>",
                            EmitType(emt, MODE_VARIABLE).string());
                }
            }
            else if (mode == (MODE_PARAMETER_IN | MODE_PARAMETER_OUT) ||
                     mode == MODE_PARAMETER_OUT) {
                builder.AppendFormat("Array<%s>",
                        EmitType(emt, MODE_VARIABLE).string());
            }
            else if (mode == (MODE_PARAMETER_OUT | PARAMETER_CALLEE)) {
                builder.AppendFormat("Array<%s>",
                        EmitType(emt, MODE_VARIABLE).string());
            }
            else if (mode == MODE_VARIABLE) {
                builder.AppendFormat("Array<%s>",
                        EmitType(emt, MODE_VARIABLE).string());
            }
            break;
        }
        case como::TypeKind::Interface: {
            como::MetaInterface* mi = mComponent->mInterfaces[mt->mIndex];
            int N = properties & TYPE_NUMBER_MASK;
            if ((properties >> (N * 2)) & TYPE_REFERENCE) {
                builder.AppendFormat("AutoPtr<%s%s>",
                        ConcatString(CanonicalizeNamespace(mi->mNamespace), "::").string(),
                        mi->mName);
                properties &= ~((TYPE_REFERENCE) << (N * 2));
                properties -= 1;
            }
            else {
                builder.AppendFormat("%s%s",
                        ConcatString(CanonicalizeNamespace(mi->mNamespace), "::").string(),
                        mi->mName);
            }
            break;
        }
        case como::TypeKind::Triple:
            if (mode == MODE_PARAMETER_IN) {
                builder.Append("const Triple&");
            }
            else {
                builder.Append("Triple");
            }
            break;
        default:
            break;
    }

    if ((properties & TYPE_NUMBER_MASK) > 0) {
        int N = properties & TYPE_NUMBER_MASK;
        for (int i = N;  i >= 1;  i--) {
            if ((properties >> (i * 2)) & TYPE_POINTER) {
                builder.Append("*");
            }
            else {
                builder.Append("&");
            }
        }
    }

    /**
     * [out, callee] hands back an address, and not a value.
     *
     * The room the answer stands in is asked for by the side that answers,
     * so what the callee is given is the place to leave that address at:
     * one pointer more than the answer itself is. A parameter written
     * `Array<T>*` in the contract is therefore `Array<T>**` in C++ - the
     * callee writes through it what it asked for, and the caller is left
     * holding the callee's.
     *
     * An argument the caller looks after keeps the shape the contract gives
     * it: there the answer is written into the caller's own room, so there
     * is one pointer less to hand over.
     *
     * A parameter the contract writes as a reference takes that star in
     * front of the `&`, and not behind it: `Array<T>*&` is a reference to
     * the pointer the callee hands back, which is a type C++ has, while
     * `Array<T>&*` would be a pointer to a reference, which is not. The
     * runtime's own two such parameters are written that way (the metadata
     * of a component, in reflection.cdl and in rpc.cdl).
     */
    if ((mode & MODE_PARAMETER_OUT) && (mode & MODE_PARAMETER_CALLEE)) {
        String type = builder.ToString();
        if (type.EndsWith("&")) {
            type = type.Substring(0, type.GetLength() - 1);
            type += "*&";
        }
        else {
            type += "*";
        }
        return type;
    }

    return builder.ToString();
}

/**
 * A floating point constant has to be emitted as the shortest text that
 * still reads back to the very same value.
 *
 * The plain "%f" that was used for a value written in decimal notation
 * keeps 6 digits after the point only, so a contract that declares
 * `const Double PI = 3.141592653589793;` was compiled into 3.141593 by
 * every client, and the metadata could not express the value it
 * promised. A value written in scientific notation keeps its 17 (9 for
 * a Float) significant digits, which round trips the value.
 */
static String EmitFloatingPointLiteral(
    /* [in] */ double value,
    /* [in] */ bool isFloat,
    /* [in] */ bool scientific)
{
    char buffer[64];

    if (isFloat) {
        float f = (float)value;
        if (scientific) {
            snprintf(buffer, sizeof(buffer), "%.8e", (double)f);
            return String(buffer);
        }
        for (int precision = 1;  precision <= 9;  precision++) {
            snprintf(buffer, sizeof(buffer), "%.*g", precision, (double)f);
            if (strtof(buffer, nullptr) == f) {
                return String(buffer);
            }
        }
    }
    else {
        if (scientific) {
            snprintf(buffer, sizeof(buffer), "%.16e", value);
            return String(buffer);
        }
        for (int precision = 1;  precision <= 17;  precision++) {
            snprintf(buffer, sizeof(buffer), "%.*g", precision, value);
            if (strtod(buffer, nullptr) == value) {
                return String(buffer);
            }
        }
    }

    return String(buffer);
}

/**
 * Emit an integral value as a C++14 binary literal, e.g. "0b1010". A negative
 * value has no binary literal form, so it falls back to a decimal one.
 */
static String EmitBinaryLiteral(
    /* [in] */ long long int value,
    /* [in] */ bool withLongSuffix)
{
    if (value < 0) {
        return withLongSuffix
                ? String::Format("%lldll", value)
                : String::Format("%lld", value);
    }

    char bits[65];
    int count = 0;
    long long int remaining = value;
    do {
        bits[count++] = (char)('0' + (remaining & 1));
        remaining >>= 1;
    } while (remaining > 0);

    char buffer[72];
    int index = 0;
    buffer[index++] = '0';
    buffer[index++] = 'b';
    for (int i = count - 1;  i >= 0;  i--) {
        buffer[index++] = bits[i];
    }
    buffer[index] = '\0';

    return withLongSuffix
            ? String::Format("%sll", buffer)
            : String(buffer);
}

/**
 * Emit a String as a valid C++ string literal. The characters that would
 * otherwise end the literal or change its meaning - the backslash, the double
 * quote and the control characters - are escaped; the remaining bytes are
 * copied verbatim. The metadata keeps the value as UTF-8, so bytes above ASCII
 * pass through untouched and the compiler maps them with the source charset
 * (UTF-8 by default), the same way the metadata stores them.
 */
static String EmitStringLiteral(
    /* [in] */ const String& value)
{
    StringBuilder builder;
    builder.Append('\"');

    const char* data = value.string();
    int length = value.IsNull() ? 0 : value.GetLength();
    for (int i = 0;  i < length;  i++) {
        unsigned char c = (unsigned char)data[i];
        switch (c) {
            case '\\': builder.Append("\\\\"); break;
            case '\"': builder.Append("\\\""); break;
            case '\n': builder.Append("\\n"); break;
            case '\r': builder.Append("\\r"); break;
            case '\t': builder.Append("\\t"); break;
            case '\a': builder.Append("\\a"); break;
            case '\b': builder.Append("\\b"); break;
            case '\f': builder.Append("\\f"); break;
            case '\v': builder.Append("\\v"); break;
            default:
                /**
                 * Use a three digit octal escape so that a following digit is
                 * never absorbed into the escape sequence, as a "\x" escape
                 * (which has no length limit) would do.
                 */
                if ((c < 0x20) || (0x7f == c)) {
                    builder.AppendFormat("\\%03o", (unsigned int)c);
                }
                else {
                    builder.AppendFormat("%c", (char)c);
                }
                break;
        }
    }

    builder.Append('\"');
    return builder.ToString();
}

String CodeGenerator::Emitter::EmitValue(
    /* [in] */ como::MetaType* mt,
    /* [in] */ como::MetaValue* mv)
{
    int N = mt->mProperties & TYPE_NUMBER_MASK;
    if ((N > 0) && (mt->mProperties & (TYPE_POINTER << 2))) {
        return ((0 == mv->mIntegralValue)
                ? "nullptr"
                : String::Format("0x%16x", mv->mIntegralValue));
    }

    switch (mt->mKind) {
        case como::TypeKind::Char:
            switch ((int)mv->mIntegralValue) {
                case '\'':
                    return "'\\''";
                case '\\':
                    return "'\\\\'";
                default:
                    if ((32 <= mv->mIntegralValue) && (mv->mIntegralValue <= 126)) {
                        return String::Format("\'%c\'", (char)mv->mIntegralValue);
                    }
                    else {
                        return String::Format("0x%x", (int)mv->mIntegralValue);
                    }
            }
        case como::TypeKind::Byte: {
            int radix = mv->mProperties & VALUE_RADIX_MASK;
            if (2 == radix) {
                return EmitBinaryLiteral((int)mv->mIntegralValue, false);
            }
            /**
             * An octal literal needs its leading "0": without it "017" would
             * be read back as the decimal 17 instead of the octal 15. The
             * hexadecimal 16 is stored as 0 because VALUE_RADIX_MASK only
             * keeps 4 bits, so any other value means hexadecimal.
             */
            const char* format = ((8 == radix)
                                  ? "0%o"
                                  : ((10 == radix) ? "%d" : "0x%x"));
            return String::Format(format, (char)mv->mIntegralValue);
        }
        case como::TypeKind::Short: {
            int radix = mv->mProperties & VALUE_RADIX_MASK;
            if (2 == radix) {
                return EmitBinaryLiteral((int)mv->mIntegralValue, false);
            }
            /**
             * An octal literal needs its leading "0": without it "017" would
             * be read back as the decimal 17 instead of the octal 15. The
             * hexadecimal 16 is stored as 0 because VALUE_RADIX_MASK only
             * keeps 4 bits, so any other value means hexadecimal.
             */
            const char* format = ((8 == radix)
                                  ? "0%o"
                                  : ((10 == radix) ? "%d" : "0x%x"));
            return String::Format(format, (short)mv->mIntegralValue);
        }
        case como::TypeKind::Integer: {
            int radix = mv->mProperties & VALUE_RADIX_MASK;
            if (2 == radix) {
                return EmitBinaryLiteral((int)mv->mIntegralValue, false);
            }
            /**
             * An octal literal needs its leading "0": without it "017" would
             * be read back as the decimal 17 instead of the octal 15. The
             * hexadecimal 16 is stored as 0 because VALUE_RADIX_MASK only
             * keeps 4 bits, so any other value means hexadecimal.
             */
            const char* format = ((8 == radix)
                                  ? "0%o"
                                  : ((10 == radix) ? "%d" : "0x%x"));
            return String::Format(format, (int)mv->mIntegralValue);
        }
        case como::TypeKind::Long: {
            int radix = mv->mProperties & VALUE_RADIX_MASK;
            if (2 == radix) {
                return EmitBinaryLiteral(mv->mIntegralValue, true);
            }
            // the leading "0" keeps an octal literal octal, see above
            const char* format = ((8 == radix)
                                  ? "0%lloll"
                                  : ((10 == radix) ? "%lldll" : "0x%llxll"));
            return String::Format(format, mv->mIntegralValue);
        }
        case como::TypeKind::Float: {
            if (mv->mProperties & VALUE_POSITIVE_INFINITY) {
                return "1.0f / 0.0f";
            }
            else if (mv->mProperties & VALUE_NEGATIVE_INFINITY) {
                return "-1.0f / 0.0f";
            }
            else if (mv->mProperties & VALUE_NAN) {
                return "0.0f / 0.0f";
            }
            return EmitFloatingPointLiteral(mv->mFloatingPointValue, true,
                    (mv->mProperties & VALUE_SCIENTIFIC_NOTATION) != 0);
        }
        case como::TypeKind::Double: {
            if (mv->mProperties & VALUE_POSITIVE_INFINITY) {
                return "1.0 / 0.0";
            }
            else if (mv->mProperties & VALUE_NEGATIVE_INFINITY) {
                return "-1.0 / 0.0";
            }
            else if (mv->mProperties & VALUE_NAN) {
                return "0.0 / 0.0";
            }
            return EmitFloatingPointLiteral(mv->mFloatingPointValue, false,
                    (mv->mProperties & VALUE_SCIENTIFIC_NOTATION) != 0);
        }
        case como::TypeKind::Boolean:
            return mv->mBooleanValue ? String("true") : String("false");
        case como::TypeKind::String:
            return EmitStringLiteral(mv->mStringValue);
        case como::TypeKind::Enum:
            return String::Format("%s::%s",
                    EmitType(mt, MODE_VARIABLE).string(), mv->mStringValue);
        case como::TypeKind::ECode:
            return String::Format("0x%08x", (int)mv->mIntegralValue);
        case como::TypeKind::HANDLE:
            return String::Format("0x%llx", mv->mIntegralValue);
        case como::TypeKind::Array:
        case como::TypeKind::CoclassID:
        case como::TypeKind::ComponentID:
        case como::TypeKind::InterfaceID:
        case como::TypeKind::Interface:
        case como::TypeKind::Triple:
        default:
            break;
    }

    return "";
}

String CodeGenerator::Emitter::EmitConstantsAndTypesRecursivelyInCpp(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    if (mn->mInterfaceWrappedIndex != -1) {
        StringBuilder sb;

        String interfaceIDInfos = EmitInterfaceIDsInCpp(mn);
        if (! interfaceIDInfos.IsEmpty()) {
            sb.Append(interfaceIDInfos);
        }
        String interfaceConstantInfos = EmitInterfaceConstantsInCpp(mn);
        if (! interfaceConstantInfos.IsEmpty()) {
            sb.Append(interfaceConstantInfos);
        }

        String contents = sb.ToString();
        if (! contents.IsEmpty()) {
            String nsStr(mn->mName);
            nsStr = nsStr.Substring(0, nsStr.LastIndexOf("::"));
            builder.Append(EmitNamespaceBegin(nsStr));
            builder.Append(contents);
            builder.Append(EmitNamespaceEnd(nsStr));
        }
    }
    else {
        StringBuilder sb;

        String constantInfos = EmitConstantsInCpp(mn);
        if (! constantInfos.IsEmpty()) {
            sb.Append(constantInfos);
        }
        String interfaceIDInfos = EmitInterfaceIDsInCpp(mn);
        if (! interfaceIDInfos.IsEmpty()) {
            sb.Append(interfaceIDInfos);
        }
        String interfaceConstantInfos = EmitInterfaceConstantsInCpp(mn);
        if (! interfaceConstantInfos.IsEmpty()) {
            sb.Append(interfaceConstantInfos);
        }
        String coclassIDInfos = EmitCoclassIDsInCpp(mn);
        if (! coclassIDInfos.IsEmpty()) {
            sb.Append(coclassIDInfos);
        }

        String contents = sb.ToString();
        if (! contents.IsEmpty()) {
            builder.Append(EmitNamespaceBegin(mn->mName));
            builder.Append(contents);
            builder.Append(EmitNamespaceEnd(mn->mName));
        }
    }

    for (int i = 0;  i < mn->mNamespaceNumber;  i++) {
        como::MetaNamespace* mnn = mn->mNamespaces[i];
        builder.Append(EmitConstantsAndTypesRecursivelyInCpp(mnn));
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitConstantsInCpp(
    /* [in] */ como::MetaNamespace* mn)
{
    if (mn->mConstantNumber == 0) {
        return nullptr;
    }

    StringBuilder builder;

    for (int i = 0;  i < mn->mConstantNumber;  i++) {
        como::MetaConstant* mc = mComponent->mConstants[mn->mConstantIndexes[i]];
        como::MetaType* mt = mComponent->mTypes[mc->mTypeIndex];
        if (mt->mKind == como::TypeKind::String) {
            builder.AppendFormat("const %s %s(%s);\n", EmitType(mt, MODE_VARIABLE).string(),
                                 mc->mName, EmitValue(mt, &mc->mValue).string());
        }
        else if ((mt->mKind == como::TypeKind::Float) || (mt->mKind == como::TypeKind::Double)) {
            builder.AppendFormat("const %s %s = %s;\n", EmitType(mt, MODE_VARIABLE).string(),
                                 mc->mName, EmitValue(mt, &mc->mValue).string());
        }
    }
    builder.Append("\n");

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceIDsInCpp(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    bool needBlankLine = false;
    for (int i = 0;  i < mn->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = InterfaceAt(mn->mInterfaceIndexes[i]);
        if ((nullptr == mi) || (mi->mProperties & TYPE_EXTERNAL)) {
            continue;
        }
        if (-1 == mn->mInterfaceWrappedIndex) {
            builder.AppendFormat("const InterfaceID IID_%s =\n", mi->mName);
            builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("{%s, &CID_%s};\n",
                           UUID::Parse(mi->mUuid)->ToString().string(), mComponent->mName);
        }
        else {
            String ns = mn->mName;
            ns = ns.Substring(ns.LastIndexOf("::") + 2, ns.GetLength());
            builder.AppendFormat("const InterfaceID %s::IID_%s =\n",
                                 ns.string(), mi->mName);
            builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("{%s, &CID_%s};\n",
                           UUID::Parse(mi->mUuid)->ToString().string(), mComponent->mName);
        }
        needBlankLine = true;
    }
    if (needBlankLine) {
        builder.Append("\n");
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitInterfaceConstantsInCpp(
    /* [in] */ como::MetaNamespace* mn)
{
    StringBuilder builder;

    bool needBlankLine = false;
    for (int i = 0;  i < mn->mInterfaceNumber;  i++) {
        como::MetaInterface* mi = InterfaceAt(mn->mInterfaceIndexes[i]);
        if ((nullptr == mi) || (mi->mProperties & TYPE_EXTERNAL)) {
            continue;
        }
        for (int j = 0;  j < mi->mConstantNumber;  j++) {
            como::MetaConstant* mc = mi->mConstants[j];
            como::MetaType* mt = mComponent->mTypes[mc->mTypeIndex];
            if ((mt->mKind == como::TypeKind::String) ||
                                        (mt->mKind == como::TypeKind::Float) ||
                                        (mt->mKind == como::TypeKind::Double)) {
                builder.AppendFormat("const %s %s::%s = %s;\n", EmitType(mt, MODE_VARIABLE).string(),
                        mi->mName, mc->mName, EmitValue(mt, &mc->mValue).string());
            }
            else {
                /**
                 * The remaining constants are declared in the interface as
                 * `static constexpr T X = value;`. The project does not use
                 * C++17, so such a member is only a declaration: as soon as
                 * a client ODR-uses it - binding it to a reference, as
                 * `EXPECT_EQ(expected, IFoo::X)` does, or taking its
                 * address - the linker asks for the definition and the
                 * client fails to link with "undefined reference to
                 * IFoo::X". Repeating the name here, without an
                 * initializer, is the definition the standard asks for.
                 */
                builder.AppendFormat("constexpr %s %s::%s;\n",
                        EmitType(mt, MODE_VARIABLE).string(), mi->mName, mc->mName);
            }
        }
        needBlankLine = true;
    }
    if (needBlankLine) {
        builder.Append("\n");
    }

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitCoclassIDsInCpp(
    /* [in] */ como::MetaNamespace*  mn)
{
    if (0 == mn->mCoclassNumber) {
        return nullptr;
    }

    StringBuilder builder;

    for (int i = 0;  i < mn->mCoclassNumber;  i++) {
        como::MetaCoclass* mk = mComponent->mCoclasses[mn->mCoclassIndexes[i]];
        builder.AppendFormat("const CoclassID CID_%s =\n", mk->mName);
        builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("{%s, &CID_%s};\n",
                UUID::Parse(mk->mUuid)->ToString().string(), mComponent->mName);
    }
    builder.Append("\n");

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitComponentID()
{
    StringBuilder builder;

    como::MetaComponent* mc = mComponent;
    builder.AppendFormat("const ComponentID CID_%s =\n", mc->mName);
    builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("{%s,\n",
                   UUID::Parse(mc->mUuid)->ToString().string());
    builder.Append(Properties::INDENT + Properties::INDENT).AppendFormat("\"%s\"};\n",
                   mc->mUri);

    return builder.ToString();
}

String CodeGenerator::Emitter::EmitDefineMacro(
    /* [in] */ const String& fullName)
{
    StringBuilder builder;

    builder.Append("__");
    builder.Append(fullName.Replace("::", "_").ToUpperCase());
    builder.Append("__");

    return builder.ToString();
}

String CodeGenerator::Emitter::CanonicalizeNamespace(
    /* [in] */ const String& ns)
{
    String canonicalizedNs = ns;
    if (canonicalizedNs.StartsWith(Namespace::GLOBAL_NAME)) {
        canonicalizedNs = canonicalizedNs.Substring(Namespace::GLOBAL_NAME.GetLength());
    }
    return canonicalizedNs.IsEmpty() ? "" : canonicalizedNs;
}

String CodeGenerator::Emitter::ConcatString(
    /* [in] */ const String& string1,
    /* [in] */ const String& string2)
{
    if (string1.IsEmpty() || string2.IsEmpty()) {
        return "";
    }

    return string1 + string2;
}

void CodeGenerator::Emitter::EmitMetadataWrapper()
{
    String path = String::Format("%s/MetadataWrapper.cpp", mOwner->mDirectory.string());
    File file(path, File::WRITE);

    if (nullptr != mOwner->mFile) {
        String str = String::Format("#include <%s>\n", path.string());
        mOwner->mFile->Write(str.string(), str.GetLength());
    }

    StringBuilder builder;

    builder.Append(mOwner->mLicense);
    builder.Append("\n");

    como::MetadataSerializer serializer(mComponent);
    serializer.Serialize();
    size_t metadataSize = serializer.GetSize();
    uintptr_t metadata = serializer.GetSerializedMetadata();

    builder.Append("#include <comodef.h>\n");
    builder.Append("#include <cstdint>\n\n");
    builder.AppendFormat("struct __MetadataWrapper__\n"
                   "{\n"
                   "    size_t          mSize;\n"
                   "    unsigned char   mMetadata[%d];\n"
                   "};\n\n", metadataSize);
    builder.Append("static const __MetadataWrapper__ comMetadata __attribute__ "
                   "((used,__section__ (\".metadata\"))) = {\n");
    builder.Append(Properties::INDENT).AppendFormat("%lu, {\n", metadataSize);
    int lineSize = 0;
    for (size_t i = 0;  i < metadataSize;  i++, lineSize++) {
        if (0 == lineSize) {
            builder.Append(Properties::INDENT);
        }
        builder.AppendFormat("0x%02x", ((unsigned char*)metadata)[i]);
        if (i == (metadataSize - 1)) {
            break;
        }
        if (lineSize < 15) {
            builder.Append(", ");
        }
        else {
            builder.Append(",\n");
            lineSize = -1;
        }
    }
    builder.Append(" }};\n\n");
    builder.Append("COM_PUBLIC extern const uintptr_t soMetadataHandle = reinterpret_cast<uintptr_t>(&comMetadata);\n");

    String data = builder.ToString();
    file.Write(data.string(), data.GetLength());
    file.Flush();
    file.Close();
}

} // namespace cdlc
