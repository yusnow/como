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
// What java answers of the piped stream pairs: unconnected, of a bad
// size, already joined, or closed out of order.
import java.io.*;
import java.util.*;

public class PP {
    interface R {
        void run() throws Exception;
    }

    static String tryIO(R r) {
        try { r.run(); return "ok"; }
        catch (NullPointerException e) { return "!NPE"; }
        catch (IllegalArgumentException e) { return "!IAE"; }
        catch (IndexOutOfBoundsException e) { return "!IOOBE"; }
        catch (IOException e) { return "!IOException(" + e.getMessage() + ")"; }
        catch (Exception e) { return "!Exception(" + e + ")"; }
    }

    public static void main(String[] args) throws Exception {
        // --- A. unconnected input side ---
        PipedInputStream un = new PipedInputStream();
        System.out.println("A1 read " + tryIO(() -> un.read()));
        System.out.println("A2 read[b,0,3] " + tryIO(() -> un.read(new byte[3], 0, 3)));
        System.out.println("A3 read[b,0,0] " + tryIO(() -> un.read(new byte[3], 0, 0)));
        System.out.println("A4 available " + tryIO(() -> un.available()));
        System.out.println("A5 close " + tryIO(() -> un.close()));
        System.out.println("A6 read after close " + tryIO(() -> un.read()));

        // --- B. unconnected output side ---
        PipedOutputStream uo = new PipedOutputStream();
        System.out.println("B1 write(1) " + tryIO(() -> uo.write(1)));
        System.out.println("B2 write[b,0,3] " + tryIO(() -> uo.write(new byte[3], 0, 3)));
        System.out.println("B3 write[b,0,0] " + tryIO(() -> uo.write(new byte[3], 0, 0)));
        System.out.println("B4 flush " + tryIO(() -> uo.flush()));
        System.out.println("B5 close " + tryIO(() -> uo.close()));

        // --- C. sizes ---
        System.out.println("C1 new PIS(0) " + tryIO(() -> new PipedInputStream(0)));
        System.out.println("C2 new PIS(-1) " + tryIO(() -> new PipedInputStream(-1)));
        System.out.println("C3 new PR(0) " + tryIO(() -> new PipedReader(0)));
        System.out.println("C4 new PR(-1) " + tryIO(() -> new PipedReader(-1)));

        // --- D. connect ---
        System.out.println("D1 in.connect(null) " + tryIO(() -> new PipedInputStream().connect(null)));
        System.out.println("D2 out.connect(null) " + tryIO(() -> new PipedOutputStream().connect(null)));
        PipedOutputStream w1 = new PipedOutputStream();
        PipedInputStream r1 = new PipedInputStream();
        System.out.println("D3 snk.connect(src) " + tryIO(() -> r1.connect(w1)));
        PipedOutputStream w2 = new PipedOutputStream();
        System.out.println("D4 w2.connect(sameSink) " + tryIO(() -> w2.connect(r1)));
        PipedInputStream r2 = new PipedInputStream();
        System.out.println("D5 r2.connect(w1) " + tryIO(() -> r2.connect(w1)));
        // char side
        PipedWriter cw1 = new PipedWriter();
        PipedReader cr1 = new PipedReader();
        System.out.println("D6 cr1.connect(cw1) " + tryIO(() -> cr1.connect(cw1)));
        PipedWriter cw2 = new PipedWriter();
        System.out.println("D7 cw2.connect(sameCr) " + tryIO(() -> cw2.connect(cr1)));
        PipedReader cr2 = new PipedReader();
        System.out.println("D8 cr2.connect(cw1) " + tryIO(() -> cr2.connect(cw1)));
        // reader closed first, then writer.connect
        PipedReader cr3 = new PipedReader();
        cr3.close();
        PipedWriter cw3 = new PipedWriter();
        System.out.println("D9 cw3.connect(closedReader) " + tryIO(() -> cw3.connect(cr3)));
        // writer closed first, then writer.connect
        PipedWriter cw4 = new PipedWriter();
        cw4.close();
        System.out.println("D10 closedCw4.connect(cr) " + tryIO(() -> cw4.connect(new PipedReader())));
        // byte pair: reader closed, then writer.connect (PipedOutputStream.connect has no closed check)
        PipedInputStream r4 = new PipedInputStream();
        r4.close();
        System.out.println("D11 w.connect(closedByteReader) " + tryIO(() -> new PipedOutputStream().connect(r4)));
        // connected char reader: writer.connect cr3 again? already covered by D9. writer already closed & connect again:
        PipedReader cr5 = new PipedReader();
        PipedWriter cw5 = new PipedWriter();
        cw5.connect(cr5);
        System.out.println("D12 cw5.connect(other) " + tryIO(() -> cw5.connect(new PipedReader())));

        // --- E. roundtrip byte ---
        PipedOutputStream ew = new PipedOutputStream();
        PipedInputStream er = new PipedInputStream(ew);
        System.out.println("E1 write5 " + tryIO(() -> { for (int i = 1; i <= 5; i++) ew.write(i); }));
        System.out.println("E2 available " + er.available());
        System.out.println("E3 read " + er.read());
        System.out.println("E4 read[b,0,4] " + tryIO(() -> {
            byte[] b = new byte[4];
            int got = er.read(b, 0, 4);
            System.out.println("   got=" + got + " data=" + b[0] + "," + b[1] + "," + b[2] + "," + b[3]);
        }));
        System.out.println("E5 write 6,7,8 " + tryIO(() -> { ew.write(6); ew.write(7); ew.write(8); }));
        System.out.println("E5b available " + er.available());
        System.out.println("E5c read[b,0,10] takes the 3 inside " + tryIO(() -> {
            byte[] b = new byte[10];
            int got = er.read(b, 0, 10);
            System.out.println("   got=" + got + " first=" + b[0]);
        }));
        ew.close();
        System.out.println("E7 read after writer close " + er.read());
        System.out.println("E8 read again " + er.read());
        System.out.println("E9 read[b,0,3] " + tryIO(() -> {
            byte[] b = new byte[3];
            int got = er.read(b, 0, 3);
            System.out.println("   got=" + got);
        }));
        System.out.println("E10 write after writer close " + tryIO(() -> ew.write(1)));
        System.out.println("E11 close twice " + tryIO(() -> ew.close()));
        System.out.println("E12 available after writer close " + er.available());

        // --- F. reader close on byte ---
        PipedOutputStream fw = new PipedOutputStream();
        PipedInputStream fr = new PipedInputStream(fw);
        fw.write(7);
        System.out.println("F1 available before close " + fr.available());
        fr.close();
        System.out.println("F2 write after reader close " + tryIO(() -> fw.write(1)));
        System.out.println("F3 read after reader close " + tryIO(() -> fr.read()));
        System.out.println("F4 read[b,0,0] after reader close " + tryIO(() -> fr.read(new byte[3], 0, 0)));
        System.out.println("F5 read[b,0,3] after reader close " + tryIO(() -> fr.read(new byte[3], 0, 3)));
        System.out.println("F6 in.close twice " + tryIO(() -> fr.close()));
        System.out.println("F7 flush after reader close " + tryIO(() -> fw.flush()));

        // --- G. len==0 orders ---
        PipedInputStream g1 = new PipedInputStream();
        System.out.println("G1 byte unconnected read[b,0,0] " + tryIO(() -> g1.read(new byte[3], 0, 0)));
        PipedReader g2 = new PipedReader();
        System.out.println("G2 char unconnected read[b,0,0] " + tryIO(() -> g2.read(new char[3], 0, 0)));
        System.out.println("G3 char unconnected read[] whole " + tryIO(() -> g2.read(new char[3])));

        // --- H. char roundtrip ---
        PipedWriter hw = new PipedWriter();
        PipedReader hr = new PipedReader(hw);
        System.out.println("H1 write(String) " + tryIO(() -> hw.write("abcd")));
        System.out.println("H2 ready " + hr.ready());
        System.out.println("H3 read " + hr.read());
        System.out.println("H4 read[c,0,3] " + tryIO(() -> {
            char[] c = new char[3];
            int got = hr.read(c, 0, 3);
            System.out.println("   got=" + got + " data=" + c[0] + c[1] + c[2]);
        }));
        System.out.println("H5 ready after drain " + hr.ready());
        hw.close();
        System.out.println("H6 read after writer close " + hr.read());
        System.out.println("H7 write after writer close " + tryIO(() -> hw.write('x')));
        System.out.println("H8 flush after writer close " + tryIO(() -> hw.flush()));

        // --- I. reader close on char ---
        PipedWriter iw = new PipedWriter();
        PipedReader ir = new PipedReader(iw);
        iw.write('q');
        ir.close();
        System.out.println("I1 write after reader close " + tryIO(() -> iw.write('a')));
        System.out.println("I2 read after reader close " + tryIO(() -> ir.read()));
        System.out.println("I3 ready after reader close " + tryIO(() -> ir.ready()));
        System.out.println("I4 flush after reader close " + tryIO(() -> iw.flush()));

        // --- J. bounds on read/write arrays ---
        PipedOutputStream jw = new PipedOutputStream();
        PipedInputStream jr = new PipedInputStream(jw);
        jw.write(new byte[]{1,2,3});
        System.out.println("J1 read[b,-1,2] " + tryIO(() -> jr.read(new byte[3], -1, 2)));
        System.out.println("J2 read[b,0,-1] " + tryIO(() -> jr.read(new byte[3], 0, -1)));
        System.out.println("J3 read[b,2,2] " + tryIO(() -> jr.read(new byte[3], 2, 2)));
        System.out.println("J4 read[b,3,0] " + tryIO(() -> jr.read(new byte[3], 3, 0)));
        System.out.println("J5 write[b,3,0] " + tryIO(() -> jw.write(new byte[3], 3, 0)));
        System.out.println("J6 write[b,-1,2] " + tryIO(() -> jw.write(new byte[3], -1, 2)));
        System.out.println("J7 char read[c,-1,2] " + tryIO(() -> {
            PipedWriter xw = new PipedWriter();
            PipedReader xr = new PipedReader(xw);
            xr.read(new char[3], -1, 2);
        }));
        System.out.println("J8 char write[c,3,0] " + tryIO(() -> {
            PipedWriter xw = new PipedWriter();
            PipedReader xr = new PipedReader(xw);
            xw.write(new char[3], 3, 0);
        }));

        // --- K. dead ends (threads) ---
        PipedOutputStream kw = new PipedOutputStream();
        PipedInputStream kr = new PipedInputStream(kw);
        Thread wt = new Thread(() -> { try { kw.write(42); } catch (IOException e) {} });
        wt.start();
        wt.join();
        System.out.println("K1 read one written by dead writer " + kr.read());
        System.out.println("K2 read after buffer empty, writer dead " + tryIO(() -> kr.read()));

        PipedOutputStream kw2 = new PipedOutputStream();
        PipedInputStream kr2 = new PipedInputStream(kw2);
        kw2.write(1);
        Thread rt = new Thread(() -> { try { kr2.read(); } catch (IOException e) {} });
        rt.start();
        rt.join();
        System.out.println("K3 write after reader thread dead " + tryIO(() -> kw2.write(2)));

        PipedReader kcr = new PipedReader();
        PipedWriter kcw = new PipedWriter(kcr);
        Thread cwt = new Thread(() -> { try { kcw.write('z'); } catch (IOException e) {} });
        cwt.start();
        cwt.join();
        System.out.println("K4 char read by main after dead writer wrote " + kcr.read());
        System.out.println("K5 char read, writer dead, empty " + tryIO(() -> kcr.read()));
    }
}
