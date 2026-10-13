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

#include "como.core.ICharSequence.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include "como/util/XMLUtils.h"
#include <comolog.h>
#include <string>

namespace como {
namespace util {

using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;

//-------------------------------------------------------------------------
// The XML that java/util/XMLUtils.java writes for a table of settings is
// its own: a DOCTYPE, a <comment> element only when there is a comment, and
// every character that may not stand in XML as it is written as an entity.
// A '"' becomes "&quot;" in a key, which stands inside an attribute, but is
// left alone in a value, which stands in the text of the element. The line
// ends - a line feed, a tab and a carriage return - are written out as the
// characters they are, not as entities. What is written out is checked
// against a JDK; see test/libcore/como/util/properties.
//-------------------------------------------------------------------------

static void AppendAsItMayStandInXml(
    /* [in, out] */ std::string& out,
    /* [in] */ const String& text,
    /* [in] */ Boolean inAnAttribute)
{
    for (Integer i = 0;  i < text.GetLength();  i++) {
        Char c = text.GetChar(i);
        switch (c) {
            case U'&':
                out += "&amp;";
                continue;
            case U'<':
                out += "&lt;";
                continue;
            case U'>':
                out += "&gt;";
                continue;
            case U'"':
                out += inAnAttribute ? "&quot;" : "\"";
                continue;
            default:
                break;
        }
        char bytes[8];
        Integer size = String::GetByteSize(c);
        String::WriteUTF8Bytes(bytes, c, size);
        out.append(bytes, static_cast<size_t>(size));
    }
}

ECode XMLUtils::Load(
    /* [in] */ IProperties* props,
    /* [in] */ IInputStream* in)
{
    if (nullptr == props || nullptr == in) {
        return E_NULL_POINTER_EXCEPTION;
    }

    /**
     * Reading settings out of XML takes a parser, and there is none in this
     * tree - java/util/XMLUtils.java reads it with one. So this is refused
     * rather than answered as done: what it used to answer is NOERROR with
     * nothing read at all, and a caller asking what it was given is told it
     * was given everything, including for a stream that holds no XML
     * whatsoever.
     */
    Logger::E("XMLUtils",
            "loadFromXML() is asked of an XML reader, and there is none");
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode XMLUtils::Save(
    /* [in] */ IProperties* props,
    /* [in] */ IOutputStream* os,
    /* [in] */ const String& comment,
    /* [in] */ const String& encoding)
{
    if (nullptr == props || nullptr == os) {
        return E_NULL_POINTER_EXCEPTION;
    }

    String enc = (encoding.IsNull() || encoding.IsEmpty()) ?
            String("UTF-8") : encoding;

    std::string xml;
    xml += "<?xml version=\"1.0\" encoding=\"";
    xml += enc.string();
    xml += "\"?>\n";
    xml += "<!DOCTYPE properties SYSTEM ";
    xml += "\"http://java.sun.com/dtd/properties.dtd\">\n";
    xml += "<properties>\n";

    if (!comment.IsNull() && comment.GetLength() > 0) {
        xml += "<comment>";
        AppendAsItMayStandInXml(xml, comment, false);
        xml += "</comment>\n";
    }

    /**
     * What is written out is the table's own settings, in the order it holds
     * them, and only those whose name and whose value are both a string -
     * which is what java/util/XMLUtils.java hands to the writer. The
     * defaults a table may have been given are not written out; they are
     * not part of the table itself.
     */
    AutoPtr<IMap> table = IMap::Probe(props);
    if (nullptr != table.Get()) {
        AutoPtr<ISet> entries;
        FAIL_RETURN(table->GetEntrySet(entries));
        AutoPtr<IIterator> it;
        FAIL_RETURN(entries->GetIterator(it));

        while (true) {
            Boolean hasNext;
            FAIL_RETURN(it->HasNext(hasNext));
            if (!hasNext) {
                break;
            }
            AutoPtr<IInterface> obj;
            FAIL_RETURN(it->Next(obj));

            AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
            if (nullptr == entry.Get()) {
                continue;
            }
            AutoPtr<IInterface> keyObj, valueObj;
            FAIL_RETURN(entry->GetKey(keyObj));
            FAIL_RETURN(entry->GetValue(valueObj));

            AutoPtr<ICharSequence> key = ICharSequence::Probe(keyObj);
            AutoPtr<ICharSequence> value = ICharSequence::Probe(valueObj);
            if (nullptr == key.Get() || nullptr == value.Get()) {
                continue;
            }
            String keyText, valueText;
            FAIL_RETURN(key->ToString(keyText));
            FAIL_RETURN(value->ToString(valueText));

            xml += "<entry key=\"";
            AppendAsItMayStandInXml(xml, keyText, true);
            xml += "\">";
            AppendAsItMayStandInXml(xml, valueText, false);
            xml += "</entry>\n";
        }
    }

    xml += "</properties>\n";

    Array<Byte> bytes(static_cast<Integer>(xml.length()));
    for (size_t i = 0;  i < xml.length();  i++) {
        bytes.Set(static_cast<Integer>(i), static_cast<Byte>(xml[i]));
    }
    return os->Write(bytes, 0, bytes.GetLength());
}

}  // namespace util
}  // namespace como
