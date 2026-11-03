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
// What java answers of removing through a Hashtable key and entry set
// (the rows of WhatTakingAPairOutThroughAViewIsAnswered).
import java.util.*;
public class HT {
    public static void main(String[] a) {
        Hashtable<String,String> t = new Hashtable<>();
        t.put("k", "v");
        System.out.println("keySet.remove(k) -> " + t.keySet().remove("k") + " size=" + t.size());
        t.put("k", "v");
        System.out.println("keySet.remove(zz) -> " + t.keySet().remove("zz") + " size=" + t.size());
        t.put("k", "v");
        try { System.out.println("keySet.remove(null) -> " + t.keySet().remove(null) + " size=" + t.size()); }
        catch (RuntimeException e) { System.out.println("keySet.remove(null) !" + e.getClass().getSimpleName() + " size=" + t.size()); }
        t.put("k", "v");
        try { System.out.println("entrySet.remove(null) -> " + t.entrySet().remove(null) + " size=" + t.size()); }
        catch (RuntimeException e) { System.out.println("entrySet.remove(null) !" + e.getClass().getSimpleName() + " size=" + t.size()); }
        t.put("k", "v");
        Map.Entry<String,String> e = t.entrySet().iterator().next();
        System.out.println("entrySet.remove(entry) -> " + t.entrySet().remove(e) + " size=" + t.size());
        t.put("k", "v");
        try { System.out.println("entrySet.remove(\"k\") -> " + t.entrySet().remove("k") + " size=" + t.size()); }
        catch (RuntimeException ex) { System.out.println("entrySet.remove(\"k\") !" + ex.getClass().getSimpleName()); }
    }
}
