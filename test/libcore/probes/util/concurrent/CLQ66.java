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
// What java answers of a ConcurrentLinkedQueue, one single-threaded
// specification at a time (the table of the concurrentlinkedqueue tests).
import java.util.*;
import java.util.concurrent.ConcurrentLinkedQueue;

/**
 * What java answers of a java.util.concurrent.ConcurrentLinkedQueue, one
 * single-threaded specification at a time.
 *
 * A specification is a list of steps separated by ';', every step answers one
 * column. A row is the specification, a bar, and the answers joined by ','.
 */
public class CLQ66
{
    static ConcurrentLinkedQueue<Object> q;

    public static void main(String[] args)
    {
        String[] specs = {
            "n;sz;ie;ta;it",
            "n;p;k;e;rm",
            "n;c:1;r:1;cl;sz",
            "n;a:1;sz;ta",
            "n;o:1;sz;ta",
            "n;a:z",
            "n;o:z",
            "n;a:1;a:2;a:3;ta;k;sz;p;sz;k;ta",
            "n;a:1;a:2;a:3;sz;ie;ta",
            "n;a:1;a:2;a:3;e;k;rm;rm;sz",
            "n;a:1;a:2;rm;rm;rm;sz",
            "n;a:x;a:y;a:x;a:w;a:x;r:x;ta;sz",
            "n;a:x;a:y;a:x;a:w;a:x;r:q;ta",
            "n;a:1;a:2;a:1;c:1;c:9;r:1;ta;sz",
            "n;a:1;a:2;a:3;r:2;ta;sz",
            "n;a:1;a:2;a:3;p;p;ta;sz",
            "n;a:1;a:2;a:3;p;k;k;sz",
            "n;c:z;r:z",
            "n;a:1;r:z;ta",
            "nc:1,2;sz;ta",
            "nc:;sz;ie;ta",
            "nc:z;sz",
            "nc:1,z;sz",
            "n;ad:1,2;sz;ta",
            "n;a:1;ad:2,3;ta;sz",
            "n;ad:;sz;ta",
            "n;adz;sz",
            "n;ad:z;sz",
            "n;a:1;ads;ta;sz",
            "n;a:1;a:2;a:3;ca:1,2;sz",
            "n;a:1;a:2;a:3;ca:1,9;sz",
            "n;a:1;a:2;a:3;ca:;sz",
            "n;a:1;a:2;a:3;caz;sz",
            "n;a:1;a:2;a:3;ra:1,2;ta;sz",
            "n;a:1;a:2;a:3;ra:9;ta;sz",
            "n;a:1;a:2;a:3;ra:;ta;sz",
            "n;a:1;a:2;a:3;raz;ta;sz",
            "n;a:1;a:2;a:3;rt:1,2;ta;sz",
            "n;a:1;a:2;a:3;rt:;ta;sz",
            "n;a:1;a:2;a:3;rt:1;ta;sz",
            "n;a:1;a:2;a:3;rtz;ta;sz",
            "n;a:1;a:2;a:3;it;ta",
            "n;a:1;a:2;a:3;ir;ta;sz",
            "n;a:1;a:2;a:3;iw;ta",
            "n;ir",
            "n;a:1;a:2;cl;sz;ie;ta;it",
            "n;a:1;a:2;cl;p;k;sz",
            "n;a:1;a:2;cl;e;rm;sz",
            "n;a:1;a:2;cl;a:3;ta;sz",
            "n;a:1;a:2;a:3;a:4;p;p;ta;sz;ie",
            "n;a:1;a:2;a:3;a:4;r:3;ta;sz",
            "n;a:1;a:2;a:3;a:4;r:1;r:1;ta;sz",
        };

        for (String spec : specs) {
            one(spec);
        }
    }

    static void one(String spec)
    {
        StringBuilder answers = new StringBuilder();
        q = null;
        for (String step : spec.split(";")) {
            String answer;
            try {
                answer = run(step);
            }
            catch (RuntimeException e) {
                answer = "!" + e.getClass().getSimpleName();
            }
            answers.append(answer).append(',');
        }
        System.out.println(spec + "|" + answers);
    }

    static String run(String step)
    {
        if (step.equals("n")) {
            q = new ConcurrentLinkedQueue<Object>();
            return "-";
        }
        if (step.equals("nc") || step.startsWith("nc:")) {
            q = new ConcurrentLinkedQueue<Object>(listOf(step.length() > 3 ? step.substring(3) : ""));
            return "-";
        }
        if (step.startsWith("a:")) {
            return String.valueOf(q.add(thing(step.substring(2))));
        }
        if (step.startsWith("o:")) {
            return String.valueOf(q.offer(thing(step.substring(2))));
        }
        if (step.equals("p")) {
            return say(q.poll());
        }
        if (step.equals("k")) {
            return say(q.peek());
        }
        if (step.equals("e")) {
            return say(q.element());
        }
        if (step.equals("rm")) {
            return say(q.remove());
        }
        if (step.startsWith("r:")) {
            return String.valueOf(q.remove(thing(step.substring(2))));
        }
        if (step.startsWith("c:")) {
            return String.valueOf(q.contains(thing(step.substring(2))));
        }
        if (step.equals("sz")) {
            return String.valueOf(q.size());
        }
        if (step.equals("ie")) {
            return String.valueOf(q.isEmpty());
        }
        if (step.equals("ta")) {
            return join(q.toArray());
        }
        if (step.equals("it")) {
            return join(q);
        }
        if (step.equals("ir")) {
            Iterator<Object> it = q.iterator();
            it.next();
            it.remove();
            return "-";
        }
        if (step.equals("iw")) {
            Iterator<Object> it = q.iterator();
            it.next();
            it.remove();
            it.remove();
            return "-";
        }
        if (step.startsWith("ad:")) {
            return String.valueOf(q.addAll(listOf(step.substring(3))));
        }
        if (step.equals("ad")) {
            return String.valueOf(q.addAll(listOf("")));
        }
        if (step.equals("adz")) {
            return String.valueOf(q.addAll(null));
        }
        if (step.equals("ads")) {
            return String.valueOf(q.addAll(q));
        }
        if (step.startsWith("ca:")) {
            return String.valueOf(q.containsAll(listOf(step.substring(3))));
        }
        if (step.equals("caz")) {
            return String.valueOf(q.containsAll(null));
        }
        if (step.startsWith("ra:")) {
            return String.valueOf(q.removeAll(listOf(step.substring(3))));
        }
        if (step.equals("raz")) {
            return String.valueOf(q.removeAll(null));
        }
        if (step.startsWith("rt:")) {
            return String.valueOf(q.retainAll(listOf(step.substring(3))));
        }
        if (step.equals("rtz")) {
            return String.valueOf(q.retainAll(null));
        }
        if (step.equals("cl")) {
            q.clear();
            return "-";
        }
        return "!UnknownStep";
    }

    static List<Object> listOf(String text)
    {
        List<Object> all = new ArrayList<Object>();
        if (text.length() == 0) {
            return all;
        }
        for (String one : text.split(",")) {
            all.add(thing(one));
        }
        return all;
    }

    static Object thing(String text)
    {
        if (text.equals("z")) {
            return null;
        }
        try {
            return Integer.valueOf(text);
        }
        catch (NumberFormatException e) {
            return text;
        }
    }

    static String say(Object o)
    {
        return o == null ? "~" : String.valueOf(o);
    }

    static String join(Object[] all)
    {
        return join(Arrays.asList(all));
    }

    static String join(Iterable<?> all)
    {
        StringBuilder sb = new StringBuilder();
        boolean first = true;
        for (Object o : all) {
            if (!first) {
                sb.append(' ');
            }
            sb.append(say(o));
            first = false;
        }
        return sb.length() == 0 ? "~" : sb.toString();
    }
}
