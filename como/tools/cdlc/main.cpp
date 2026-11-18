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

#include <stdlib.h>
#include <string.h>
#include "ast/Module.h"
#include "codegen/CodeGenerator.h"
#include "metadata/Metadata.h"
#include "metadata/MetadataBuilder.h"
#include "metadata/MetadataDumper.h"
#include "metadata/MetadataUtils.h"
#include "parser/Parser.h"
#include "util/File.h"
#include "util/Logger.h"
#include "util/Options.h"
#include "util/Properties.h"
#include "util/ElfProxyBuilder.h"

using namespace cdlc;

static const char* TAG = "cdlc";

static bool is_so_name(const char *name)
{
    if (nullptr == name) {
        return false;
    }

    const char *p = strstr(name, ".so");
    if (nullptr == p) {
        return false;
    }

    // Must match to end of string or version number
    if ('\0' == p[3]) {
        return true;
    }

    if ('.' == p[3]) {  // .so.xxx
        return true;
    }

    return false;
}

int main(int argc, char** argv)
{
    // The hints a module earns (see the checker below) are worth seeing, so the
    // level stands at warning: what is said is said, what is debugged is not.
    Logger::SetLevel(Logger::WARNING);

    Options options(argc, argv);

    if (options.DoShowUsage()) {
        options.ShowUsage();
        return 0;
    }

    if (options.DoShowVersion()) {
        options.ShowVersion();
        return 0;
    }

    if (options.HasErrors()) {
        options.ShowErrors();
        return 0;
    }

    std::shared_ptr<como::MetaComponent> component;
    Parser parser(&options);

    // cdlc -c
    if (options.DoCompile()) {
        if (! parser.Parse(options.GetSourceFile())) {
            Logger::E(TAG, "Parsing failed, source file: %s",
                                              options.GetSourceFile().string());
            return -1;
        }

        if (options.DoDumpAST()) {
            AutoPtr<Module> module = parser.GetCompiledModule();
            printf("%s", module->Dump("").string());
        }

        MetadataBuilder builder(parser.GetCompiledModule());
        component = builder.Build();
        if (nullptr == component) {
            Logger::E(TAG, "Generate metadata failed.");
            return -1;
        }

        // cdlc -dump-metadata
        if (options.DoDumpMetadata()) {
            MetadataDumper dumper(component.get());
            printf("%s", dumper.Dump("").string());
        }

        // cdlc -save-metadata
        if (options.DoSaveMetadata()) {
            std::vector<std::string> methods;
            std::vector<std::string> missing;
            bool foundClass = false;
            como::MetaComponent* mc = component.get();

            for (int i = 0;  (! foundClass) && (i < mc->mCoclassNumber);  i++) {
                como::MetaCoclass* mk = mc->mCoclasses[i];

                if (strcmp(mk->mName, "Class") != 0) {
                    /**
                     * coclass Class represents the static method of the
                     * component, and it is equivalent to a keyword.
                     */
                    continue;
                }

                foundClass = true;

                for (int j = 0;  j < mk->mInterfaceNumber;  j++) {
                    int index = mk->mInterfaceIndexes[j];

                    if ((index < 0) || (index >= mc->mInterfaceNumber)) {
                        Logger::E(TAG, "The interface listed at %d of the"
                                  " coclass \"%s\" is not one of this"
                                  " component's interfaces (index %d).",
                                  j, mk->mName, index);
                        continue;
                    }

                    como::MetaInterface* mi = mc->mInterfaces[index];
                    if ((mi->mProperties & TYPE_EXTERNAL) || (mi->mOuterInterfaceIndex != -1))  {
                        continue;
                    }

                    for (int k = 0;  k < mi->mMethodNumber;  k++) {
                        como::MetaMethod* mm = mi->mMethods[k];
                        std::string method(mm->mName);
                        methods.emplace_back(method);
                        //mm->mSignature;
                        //mm->mStrContractBlock;
                    }
                }
            }

            como::MetadataSerializer serializer(mc);
            serializer.Serialize();
            size_t metadataSize = serializer.GetSize();
            uintptr_t metadata = serializer.GetSerializedMetadata();

            if (is_so_name(options.GetSaveFile().string())) {
                std::string origin_so = options.GetSaveFile().string();
                std::string output_so;

                if (Properties::Get().GetStrictNaming() != 0) {
                    AutoPtr<Module> module = parser.GetCompiledModule();
                    output_so = std::string(module->GetName().string())+ ".so";
                }
                else {
                    output_so = File::AddComoToPath(origin_so);
                }

                if (! BuildElfProxy(origin_so, output_so,
                                    reinterpret_cast<void*>(metadata), metadataSize,
                                    methods, missing)) {
                    Logger::E("cdlc", "Write COMO metadata into \"%s\" failed, "
                                      "The file that needs to be generated is \"%s\".",
                                      origin_so.c_str(), output_so.c_str());
                    return -1;
                }

                if (Properties::Get().GetStrictNaming() != 0) {
                    if (! foundClass) {
                        Logger::E("cdlc", "Not found coclass \"Class\" in the .cdl file.");
                    }

                    if (missing.size() > 0) {
                        Logger::E("cdlc",
                                  "Not all the symbols to be referenced were exported in the .so file: %s",
                                  origin_so.c_str());
                        for (const std::string& s : missing) {
                            printf("%s  ", s.c_str());
                        }
                        puts("");

                        return -1;
                    }
                }
            }
            else {
                File file(options.GetSaveFile(), File::WRITE);
                if (! file.IsValid()) {
                    Logger::E("cdlc", "Create metadata file \"%s\" failed.",
                                                           file.GetPath().string());
                    return -1;
                }

                if (! file.Write(reinterpret_cast<void*>(metadata), metadataSize)) {
                    Logger::E("cdlc", "Write metadata file \"%s\" failed.",
                                                           file.GetPath().string());
                    return -1;
                }
                file.Flush();
                file.Close();
            }

            component = nullptr;
        }
    }

    // cdlc     -gen                        -ComoMetadataReader
    if (options.DoGenerateCode() || options.DoComoMetadataReader()) {
        if (nullptr == component) {
            void* metadata = MetadataUtils::ReadMetadata(
                                        options.DoSaveMetadata()
                                            ? options.GetSaveFile()
                                            : options.GetMetadataFile(),
                                        options.DoSaveMetadata()
                                            ? MetadataUtils::TYPE_METADATA
                                            : options.GetMetadataFileType());
            if (nullptr == metadata) {
                Logger::E("cdlc", "Read metadata from \"%s\" failed.",
                        options.GetMetadataFile().string());
                return -1;
            }

            como::MetadataSerializer serializer;
            serializer.Deserialize(reinterpret_cast<uintptr_t>(metadata));
            component.reset(
                    reinterpret_cast<como::MetaComponent*>(metadata),
                    [](como::MetaComponent* p){ free(p); });
        }
    }

    // cdlc -ComoMetadataReader
    // The dump must stand BEFORE the code generation: the generation of a
    // component ends in MetadataSerializer::Serialize, which turns the
    // pointers of the metadata into offsets of the block IN PLACE, so that
    // a dump taken afterwards dereferences an offset as a pointer and the
    // process dies. What the dump answers is the metadata as it was read,
    // which is what -ComoMetadataReader of a .so answers as well.
    if (options.DoComoMetadataReader()) {
        MetadataDumper dumper(component.get());
        printf("%s", dumper.Dump("").string());
    }

    // cdlc -gen
    if (options.DoGenerateCode()) {
        if (options.GetCodegenDirectory().IsEmpty()) {
            Logger::E("cdlc", "The code generation directory has not been specified. "
                              "Please specify it through: -d <directory>");
            return -2;
        }

        CodeGenerator generator;
        generator.SetMetadata(component.get());
        generator.SetMode(Properties::Get().GetMode());
        generator.SetDirectory(options.GetCodegenDirectory());
        generator.Generate();
    }

    return 0;
}
