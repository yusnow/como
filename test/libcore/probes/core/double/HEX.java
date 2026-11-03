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
// What java answers of hexadecimal literals whose exponent stands at
// the ends (the rows of AHexadecimalLiteralWithAnExponentAtTheEnds).
public class HEX {
    static void t(String s) {
        try {
            double d = Double.parseDouble(s);
            System.out.println(s + " -> " + Double.toHexString(d));
        } catch (Throwable e) {
            System.out.println(s + " -> !" + e.getClass().getSimpleName());
        }
    }
    public static void main(String[] a) {
        t("0x1p-2000000000");
        t("0x1p-999999999999999999");
        t("0x1p2147483647");
        t("0x1.fffffffffffffp1023");
        t("0x1p-1074");
        t("0x1p-1075");
        t("0x0.0000000000001p-1022");
        t("0x1.0p-999999");
        t("0x123456789abcdef0123456789p0");
        t("0x1p-1023");
    }
}
