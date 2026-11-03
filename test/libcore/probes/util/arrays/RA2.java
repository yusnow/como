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
// The same question over more shapes of list and collection.
import java.util.*;
public class RA2 {
    static void ask(String what, List<Integer> l, Collection<Integer> c, boolean removeAll) {
        try {
            boolean r = removeAll ? l.removeAll(c) : l.retainAll(c);
            System.out.println(what + " -> " + r + " left=" + l);
        } catch (RuntimeException e) {
            System.out.println(what + " !" + e.getClass().getSimpleName() + " left=" + l);
        }
    }
    public static void main(String[] a) {
        ask("ra:1   ", Arrays.asList(1,2,3), Arrays.asList(1), true);
        ask("ra:9   ", Arrays.asList(1,2,3), Arrays.asList(9), true);
        ask("ra:     ", Arrays.asList(1,2,3), new ArrayList<Integer>(), true);
        ask("ra:self ", Arrays.asList(1,2,3), null, true);
        ask("rt:1   ", Arrays.asList(1,2,3), Arrays.asList(1), false);
        ask("rt:1,2 ", Arrays.asList(1,2,3), Arrays.asList(1,2), false);
        ask("rt:9   ", Arrays.asList(1,2,3), Arrays.asList(9), false);
        ask("rt:     ", Arrays.asList(1,2,3), new ArrayList<Integer>(), false);
        List<Integer> s = Arrays.asList(1,2,3);
        try { System.out.println("ra:self -> " + s.removeAll(s) + " left=" + s); }
        catch (RuntimeException e) { System.out.println("ra:self !" + e.getClass().getSimpleName() + " left=" + s); }
        List<Integer> t = Arrays.asList(1,2,3);
        try { System.out.println("rt:self -> " + t.retainAll(t) + " left=" + t); }
        catch (RuntimeException e) { System.out.println("rt:self !" + e.getClass().getSimpleName() + " left=" + t); }
    }
}
