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
// What java answers of removeAll, retainAll and remove on the fixed
// size list that Arrays.asList gives (the rows of the arrays tests).
import java.util.*;
public class RA {
    public static void main(String[] a) {
        List<Integer> l = Arrays.asList(1, 2, 3);
        try {
            System.out.println("removeAll -> " + l.removeAll(new ArrayList<Integer>(Arrays.asList(1))));
        } catch (RuntimeException e) {
            System.out.println("removeAll !" + e.getClass().getSimpleName() + " left=" + l);
        }
        List<Integer> m = Arrays.asList(1, 2, 3);
        try {
            System.out.println("retainAll -> " + m.retainAll(new ArrayList<Integer>(Arrays.asList(1))));
        } catch (RuntimeException e) {
            System.out.println("retainAll !" + e.getClass().getSimpleName() + " left=" + m);
        }
        List<Integer> n = Arrays.asList(1, 2, 3);
        try {
            System.out.println("remove(obj) -> " + n.remove(Integer.valueOf(1)));
        } catch (RuntimeException e) {
            System.out.println("remove(obj) !" + e.getClass().getSimpleName() + " left=" + n);
        }
        List<Integer> p = Arrays.asList(1, 2, 3);
        try {
            p.clear();
            System.out.println("clear -> ok left=" + p);
        } catch (RuntimeException e) {
            System.out.println("clear !" + e.getClass().getSimpleName() + " left=" + p);
        }
    }
}
