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
// What java answers of Collections.emptyMap: remove, clear and put.
import java.util.*;
public class EM {
    public static void main(String[] a) {
        Map<String,String> m = Collections.emptyMap();
        System.out.println("remove -> " + m.remove("A"));
        System.out.println("remove(missing) -> " + m.remove("ZZ"));
        System.out.println("size -> " + m.size());
        try { m.clear(); System.out.println("clear -> ok"); } catch (RuntimeException e) { System.out.println("clear !" + e.getClass().getSimpleName()); }
        try { m.put("A","a"); } catch (RuntimeException e) { System.out.println("put !" + e.getClass().getSimpleName()); }
    }
}
