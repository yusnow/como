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
// What java answers when the significand of a decimal literal is zero
// and the exponent is not (the rows of AZeroSignificandIs...).
public class ZERO {
    static void t(String s) {
        double d = Double.parseDouble(s);
        System.out.println(s + " -> " + Long.toHexString(Double.doubleToRawLongBits(d)));
    }
    public static void main(String[] a) {
        t("0e400"); t("0e309"); t("0e2147483647"); t("0.0e999999");
        t("-0e999999"); t("0.000e309"); t("0e-2147483647"); t("0e999999999999999999");
        t("0x0p2147483647");
    }
}
