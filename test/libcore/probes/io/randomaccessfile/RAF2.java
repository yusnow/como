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
// The edges of a RandomAccessFile, as java draws them (the rows of
// WhatJavaAnswersOfTheEdgesOfAFileAtAPlace).
import java.io.*;

/** The edges of a RandomAccessFile, as java draws them. */
public class RAF2
{
    static RandomAccessFile f;

    static void say(String tag, Object answer)
    {
        System.out.println(tag + "|" + answer);
    }

    public static void main(String[] a) throws Exception
    {
        File tmp = File.createTempFile("como_raf2_java_", ".tmp");
        tmp.deleteOnExit();
        f = new RandomAccessFile(tmp, "rw");
        f.write("ABCD".getBytes("ISO-8859-1"));

        byte[] b = new byte[4];

        try { f.seek(-1); say("seek.negative", "-"); }
        catch (IOException e) { say("seek.negative", "!IOException"); }

        Long where = f.getFilePointer();
        say("pointer.after.seek.negative", where);

        try { f.setLength(-1); say("setLength.negative", "-"); }
        catch (IOException e) { say("setLength.negative", "!IOException"); }

        f.seek(0);
        try { f.read(b, -1, 2); say("read.offset.negative", "-"); }
        catch (IndexOutOfBoundsException e) { say("read.offset.negative", "!IndexOutOfBoundsException"); }

        f.seek(0);
        try { f.read(b, 0, -1); say("read.length.negative", "-"); }
        catch (IndexOutOfBoundsException e) { say("read.length.negative", "!IndexOutOfBoundsException"); }

        f.seek(0);
        try { f.read(b, 1, 4); say("read.past.room", "-"); }
        catch (IndexOutOfBoundsException e) { say("read.past.room", "!IndexOutOfBoundsException"); }

        f.seek(0);
        try { f.write(b, -1, 2); say("write.offset.negative", "-"); }
        catch (IndexOutOfBoundsException e) { say("write.offset.negative", "!IndexOutOfBoundsException"); }

        f.seek(0);
        try { f.readFully(b, -1, 2); say("readFully.offset.negative", "-"); }
        catch (IndexOutOfBoundsException e) { say("readFully.offset.negative", "!IndexOutOfBoundsException"); }

        // A boolean is a byte, and any byte but zero is true.
        f.seek(0);
        f.writeByte(2);
        f.seek(0);
        say("boolean.from.two", f.readBoolean());
        f.seek(0);
        f.writeByte(0);
        f.seek(0);
        say("boolean.from.zero", f.readBoolean());

        // Writing past the end leaves the room before it as zeros.
        f.setLength(0);
        f.seek(3);
        f.writeByte('Z');
        say("length.after.write.past.end", f.length());
        f.seek(0);
        say("bytes.before.the.Z", f.read() + ":" + f.read() + ":" + f.read() + ":" + f.read());

        // A text too long to be written as a modified UTF-8 run with two bytes
        // of length in front of it.
        StringBuilder huge = new StringBuilder();
        for (int i = 0; i < 70000; i++) {
            huge.append('a');
        }
        f.setLength(0);
        f.seek(0);
        try { f.writeUTF(huge.toString()); say("writeUTF.too.long", "-"); }
        catch (UTFDataFormatException e) { say("writeUTF.too.long", "!UTFDataFormatException"); }

        // Closing twice is no error, and the file answers afterwards.
        f.close();
        try { f.close(); say("close.twice", "-"); }
        catch (IOException e) { say("close.twice", "!IOException"); }

        tmp.delete();
    }
}
