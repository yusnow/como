//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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
//
// A probe of the desktop JDK: the truth machine whose printed answers are
// the right hand side of a table-driven test in this repository. Run it with
// javac + java; what it prints is what the test expects of COMO.
//
// One scripted run over a RandomAccessFile, answered the way java
// answers it (the table of WhatJavaAnswersOfARunOverAFileAtAPlace).
import java.io.*;

/** What java answers of a RandomAccessFile, one scripted run at a time. */
public class RAF
{
    static RandomAccessFile f;
    static StringBuilder out = new StringBuilder();

    static void say(String tag, Object answer)
    {
        out.append(tag).append('|').append(answer).append('\n');
    }

    public static void main(String[] a) throws Exception
    {
        File tmp = File.createTempFile("como_raf_java_", ".tmp");
        tmp.deleteOnExit();

        f = new RandomAccessFile(tmp, "rw");

        say("open.length", f.length());
        f.write("ABC".getBytes("ISO-8859-1"));
        say("write.ABC", "-");
        say("write.pointer", f.getFilePointer());
        say("length.after", f.length());

        f.seek(1);
        say("read.at1", f.read());
        f.seek(3);
        say("read.at.eof", f.read());

        byte[] b = new byte[4];
        say("read.empty.at.eof", f.read(b, 0, 0));
        f.seek(0);
        say("read.two", f.read(b, 0, 2) + ":" + (char) b[0] + (char) b[1]);

        f.setLength(1);
        say("setLength.1.length", f.length());
        f.seek(1);
        say("read.after.shrink", f.read());
        f.setLength(5);
        say("setLength.5.length", f.length());
        f.seek(2);
        say("read.grown.byte", f.read());
        f.seek(0);
        say("readInt.after.grow", f.readInt());

        f.seek(0);
        f.writeInt(0x01020304);
        f.seek(0);
        say("readInt", f.readInt());

        f.seek(0);
        f.writeShort(0x0102);
        f.seek(0);
        say("readUnsignedShort", f.readUnsignedShort());

        f.seek(0);
        f.writeByte(0xFF);
        f.seek(0);
        say("readUnsignedByte", f.readUnsignedByte());
        f.seek(0);
        say("readByte", f.readByte());

        f.seek(0);
        f.writeFloat(1.5f);
        f.seek(0);
        say("readFloat", f.readFloat());

        f.seek(0);
        f.writeDouble(2.5);
        f.seek(0);
        say("readDouble", f.readDouble());

        f.seek(0);
        f.writeChar('A');
        f.seek(0);
        say("readChar", (int) f.readChar());

        f.seek(0);
        f.writeBoolean(true);
        f.seek(0);
        say("readBoolean", f.readBoolean());

        f.seek(0);
        f.writeBytes("XY");
        f.seek(0);
        say("readBytes", f.read() + ":" + f.read());

        f.seek(0);
        f.writeChars("AZ");
        f.seek(0);
        say("readChars", (int) f.readChar() + ":" + (int) f.readChar());

        f.seek(0);
        f.writeUTF("h\u00e9llo");
        say("writeUTF.pointer", f.getFilePointer());
        f.seek(0);
        say("readUTF", f.readUTF());

        f.seek(0);
        say("skip.negative", f.skipBytes(-1));
        f.seek(0);
        say("skip.past.end", f.skipBytes(1000) + ":" + f.getFilePointer());

        byte[] big = new byte[100000];
        f.seek(0);
        try {
            f.readFully(big, 0, 100000);
            say("readFully.past.end", "-");
        }
        catch (EOFException e) {
            say("readFully.past.end", "!EOFException");
        }
        try {
            f.readFully(b, 0, 5);
            say("readFully.more.than.room", "-");
        }
        catch (IndexOutOfBoundsException e) {
            say("readFully.more.than.room", "!IndexOutOfBoundsException");
        }
        say("pointer.after.readFully", f.getFilePointer());

        f.close();
        try {
            f.read();
            say("read.after.close", "-");
        }
        catch (IOException e) {
            say("read.after.close", "!IOException");
        }

        System.out.print(out);
        tmp.delete();
    }
}
