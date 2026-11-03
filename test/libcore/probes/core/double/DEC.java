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
// What java answers of nasty decimal literals, as raw bits (the
// differential rows of the StringToReal and double tests).
public class DEC {
    static void t(String s) {
        try {
            double d = Double.parseDouble(s);
            System.out.println(s + " -> " + Long.toHexString(Double.doubleToRawLongBits(d)));
        } catch (Throwable e) {
            System.out.println(s + " -> !" + e.getClass().getSimpleName());
        }
    }
    public static void main(String[] a) {
        t("4.9e-324");
        t("2.5e-324");
        t("2.4e-324");
        t("1e-320");
        t("2.2250738585072011e-308");
        t("2.2250738585072014e-308");
        t("1.7976931348623157e308");
        t("1.7976931348623159e308");
        t("1e309");
        t("1e-400");
        t("9007199254740993");
        t("0.1");
        t("3.141592653589793238462643383279");
        t("1.00000000000000011102230246251565404236316680908203125");
        t("1e23");
        t("8.98846567431158e307");
        t("123456789012345678901234567890");
        t("-0.0");
        t("0e2147483647");
        t("1e-2147483647");
    }
}
