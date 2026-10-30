/*
 * A window of a window of a java.util.TreeMap, and the views of a window
 * read as collections.
 *
 * This one needs a little base of its own: it imports and15.java.util.TreeMap,
 * which is Android's libcore/ojluni/src/main/java/java/util/TreeMap.java with
 * the package renamed and "import java.util.*;" added, compiled together with
 * AbstractMap, AbstractSet and AbstractCollection done the same way (the same
 * base the batch-34 TreeSet, batch-35 TreeMap and batch-36 HashSet tables were
 * read from).  The reason for using Android's source and not the desktop JDK
 * is the "Android-changed" edge case in AscendingSubMap.headMap/tailMap.
 *
 *   mkdir -p and15/java/util && cd and15
 *   cp <android>/java/util/{TreeMap,AbstractMap,AbstractSet,AbstractCollection}.java java/util/
 *   sed -i 's/^package java.util;/package and15.java.util;/' java/util/*.java
 *   sed -i 's/^package and15.java.util;/package and15.java.util;\n\nimport java.util.*;/' java/util/*.java
 *   javac -d out java/util/*.java TN147.java && java -cp out TN147 > tn147.txt
 *
 * The rows are read by test/libcore/como/util/treemap/main.cpp (the same
 * little language every table there speaks); "mkv:" cuts a window out of the
 * window the spec stands on rather than out of the whole map.
 */
/*
 * The oracle for "a window of a window" of a java.util.TreeMap.
 *
 * The rows are read by test/libcore/como/util/treemap/main.cpp, which speaks
 * the same little language: a spec is a run of steps separated by ';', and one
 * ask is put to the map (or to the window its spec ends on).  A window of a
 * window is made with mkv:, which takes the window it is standing on instead
 * of the map.
 *
 * Printed as:  Q <0x10> spec <0x10> ask <0x10> answer
 * An answer that is a refusal is "!" and the simple name of the exception;
 * "~" is nothing at all.
 */
/*
 * The oracle for "a window of a window" of a java.util.TreeMap.
 *
 * The rows are read by test/libcore/como/util/treemap/main.cpp, which speaks
 * the same little language: a spec is a run of steps separated by ';', and one
 * ask is put to the map (or to the window its spec ends on).  A window of a
 * window is made with mkv:, which takes the window it is standing on instead
 * of the map.
 *
 * Printed as:  Q <0x10> spec <0x10> ask <0x10> answer
 * An answer that is a refusal is "!" and the simple name of the exception;
 * "~" is nothing at all.
 */
/*
 * The oracle for "a window of a window" of a java.util.TreeMap.
 *
 * The rows are read by test/libcore/como/util/treemap/main.cpp, which speaks
 * the same little language: a spec is a run of steps separated by ';', and one
 * ask is put to the map (or to the window its spec ends on).  A window of a
 * window is made with mkv:, which takes the window it is standing on instead
 * of the map.
 *
 * Printed as:  Q <0x10> spec <0x10> ask <0x10> answer
 * An answer that is a refusal is "!" and the simple name of the exception;
 * "~" is nothing at all.
 */
import and15.java.util.TreeMap;
import java.util.ArrayList;
import java.util.Collection;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.NavigableMap;
import java.util.NavigableSet;
import java.util.Set;

public class TN147 {

    static final char SEP = 0x10;

    static NavigableMap<Object, Object> map;
    static NavigableMap<Object, Object> view;

    /** "1,2,3" or "1=101,2=102"; "~" is no map at all. */
    static NavigableMap<Object, Object> mapOf(String spec) {
        if (spec.equals("~")) {
            return null;
        }
        NavigableMap<Object, Object> m = new TreeMap<Object, Object>();
        if (spec.length() > 0) {
            for (String one : spec.split(",")) {
                int eq = one.indexOf('=');
                if (eq < 0) {
                    Integer k = box(one);
                    m.put(k, k == null ? null : Integer.valueOf(k.intValue() + 100));
                } else {
                    m.put(box(one.substring(0, eq)), box(one.substring(eq + 1)));
                }
            }
        }
        return m;
    }

    static Integer box(String tok) {
        if (tok.equals("~")) {
            return null;
        }
        return Integer.valueOf(tok);
    }

    static String say(Object o) {
        return o == null ? "~" : o.toString();
    }

    static String sayEntry(Map.Entry<Object, Object> e) {
        if (e == null) {
            return "~";
        }
        return say(e.getKey()) + "=" + say(e.getValue());
    }

    static String sayEntries(NavigableMap<Object, Object> m) {
        StringBuilder b = new StringBuilder();
        for (Object o : m.entrySet()) {
            Map.Entry<?, ?> e = (Map.Entry<?, ?>) o;
            if (b.length() > 0) {
                b.append(',');
            }
            b.append(say(e.getKey())).append('=').append(say(e.getValue()));
        }
        return b.toString();
    }

    /** One window made out of cur: hm/tm/sm/dm, the same spelling the map uses. */
    static NavigableMap<Object, Object> window(NavigableMap<Object, Object> cur, String tail) {
        if (tail.equals("dm")) {
            return cur.descendingMap();
        }
        if (tail.startsWith("hm:")) {
            String p = tail.substring(3);
            int c = p.lastIndexOf(',');
            if (c < 0) {
                return (NavigableMap<Object, Object>) cur.headMap(box(p));
            }
            boolean inc = p.substring(c + 1).equals("true");
            return cur.headMap(box(p.substring(0, c)), inc);
        }
        if (tail.startsWith("tm:")) {
            String p = tail.substring(3);
            int c = p.lastIndexOf(',');
            if (c < 0) {
                return (NavigableMap<Object, Object>) cur.tailMap(box(p));
            }
            boolean inc = p.substring(c + 1).equals("true");
            return cur.tailMap(box(p.substring(0, c)), inc);
        }
        if (tail.startsWith("sm:")) {
            String p = tail.substring(3);
            int q = p.indexOf(',');
            int q2 = q < 0 ? -1 : p.indexOf(',', q + 1);
            if (q2 < 0) {
                return (NavigableMap<Object, Object>) cur.subMap(box(p.substring(0, q)), box(p.substring(q + 1)));
            }
            Object from = box(p.substring(0, q));
            boolean fi = p.substring(q + 1, q2).equals("true");
            String rest = p.substring(q2 + 1);
            int r = rest.indexOf(',');
            Object to = box(rest.substring(0, r));
            boolean ti = rest.substring(r + 1).equals("true");
            return cur.subMap(from, fi, to, ti);
        }
        throw new IllegalArgumentException("no such window: " + tail);
    }

    /** One op that changes the map it is given. "" or "done", else what it handed back. */
    static String doOp(NavigableMap<Object, Object> m, String op) {
        if (m == null) {
            return "";
        }
        int colon = op.indexOf(':');
        String tag = colon < 0 ? op : op.substring(0, colon);
        String tail = colon < 0 ? "" : op.substring(colon + 1);
        if (tag.equals("p")) {
            Integer k = box(tail);
            return say(m.put(k, k == null ? null : Integer.valueOf(k.intValue() + 100)));
        }
        if (tag.equals("pv")) {
            int eq = tail.lastIndexOf('=');
            return say(m.put(box(tail.substring(0, eq)), box(tail.substring(eq + 1))));
        }
        if (tag.equals("pa")) {
            Integer k = box(tail);
            return say(m.putIfAbsent(k, k == null ? null : Integer.valueOf(k.intValue() + 100)));
        }
        if (tag.equals("rm")) {
            return say(m.remove(box(tail)));
        }
        if (tag.equals("pal")) {
            NavigableMap<Object, Object> src = mapOf(tail);
            if (src == null) {
                throw new NullPointerException("putAll(null)");
            }
            m.putAll(src);
            return "done";
        }
        if (tag.equals("cl")) {
            m.clear();
            return "done";
        }
        if (tag.equals("vrm")) {
            return m.values().remove(box(tail)) ? "true" : "false";
        }
        if (tag.equals("pfe")) {
            return sayEntry(m.pollFirstEntry());
        }
        if (tag.equals("ple")) {
            return sayEntry(m.pollLastEntry());
        }
        throw new IllegalArgumentException("no such op: " + op);
    }

    /** Walks a spec: "" if it went through, else "!Xxx" of the step that did not. */
    static String walk(String spec) {
        map = null;
        view = null;
        for (String one : spec.split(";")) {
            if (one.length() == 0) {
                continue;
            }
            int colon = one.indexOf(':');
            String tag = colon < 0 ? one : one.substring(0, colon);
            String tail = colon < 0 ? "" : one.substring(colon + 1);
            try {
                if (tag.equals("new")) {
                    map = new TreeMap<Object, Object>();
                    view = null;
                } else if (tag.equals("col")) {
                    map = mapOf(tail);
                    view = null;
                } else if (tag.equals("mk")) {
                    view = window(map, tail);
                } else if (tag.equals("mkv")) {
                    view = window(view == null ? map : view, tail);
                } else if (tag.equals("do")) {
                    doOp(view == null ? map : view, tail);
                } else if (tag.equals("vo")) {
                    // kept for the same spelling the older probe used
                    doOp(view == null ? map : view, tail);
                } else {
                    doOp(map, one);
                }
            } catch (RuntimeException e) {
                return "!" + e.getClass().getSimpleName();
            } catch (Error e) {
                return "!" + e.getClass().getSimpleName();
            }
        }
        return "";
    }

    /** One question put to the map, or to the window when the question starts with v. */
    static String answer(String ask) {
        boolean onView = ask.startsWith("v") && view != null;
        NavigableMap<Object, Object> m = onView ? view : map;
        String bare = onView ? ask.substring(1) : ask;
        if (m == null) {
            return "!NoMap";
        }
        int colon = bare.indexOf(':');
        String tag = colon < 0 ? bare : bare.substring(0, colon);
        String tail = colon < 0 ? "" : bare.substring(colon + 1);
        try {
            if (tag.equals("str")) {
                return m.toString();
            }
            if (tag.equals("size")) {
                return Integer.toString(m.size());
            }
            if (tag.equals("empty")) {
                return m.isEmpty() ? "true" : "false";
            }
            if (tag.equals("hash")) {
                return Integer.toString(m.hashCode());
            }
            if (tag.equals("eqself")) {
                return m.equals(m) ? "true" : "false";
            }
            if (tag.equals("ks")) {
                return m.keySet().toString();
            }
            if (tag.equals("allv")) {
                return m.values().toString();
            }
            if (tag.equals("es")) {
                return m.entrySet().toString();
            }
            if (tag.equals("esit")) {
                return sayEntries(m);
            }
            if (tag.equals("dks")) {
                return m.descendingKeySet().toString();
            }
            if (tag.equals("fe")) {
                return sayEntry(m.firstEntry());
            }
            if (tag.equals("le")) {
                return sayEntry(m.lastEntry());
            }
            if (tag.equals("fk")) {
                return say(m.firstKey());
            }
            if (tag.equals("lk")) {
                return say(m.lastKey());
            }
            if (tag.equals("get")) {
                return say(m.get(box(tail)));
            }
            if (tag.equals("has")) {
                return m.containsKey(box(tail)) ? "true" : "false";
            }
            if (tag.equals("hasv")) {
                return m.containsValue(box(tail)) ? "true" : "false";
            }
            if (tag.equals("ce")) {
                return sayEntry(m.ceilingEntry(box(tail)));
            }
            if (tag.equals("fl")) {
                return sayEntry(m.floorEntry(box(tail)));
            }
            if (tag.equals("he")) {
                return sayEntry(m.higherEntry(box(tail)));
            }
            if (tag.equals("lo")) {
                return sayEntry(m.lowerEntry(box(tail)));
            }
            if (tag.equals("ck")) {
                return say(m.ceilingKey(box(tail)));
            }
            if (tag.equals("flk")) {
                return say(m.floorKey(box(tail)));
            }
            if (tag.equals("hk")) {
                return say(m.higherKey(box(tail)));
            }
            if (tag.equals("lok")) {
                return say(m.lowerKey(box(tail)));
            }
            if (tag.equals("allhas")) {
                return m.values().contains(box(tail)) ? "true" : "false";
            }
            if (tag.equals("allrm")) {
                return m.values().remove(box(tail)) ? "true" : "false";
            }
            if (tag.equals("kshas")) {
                return m.keySet().contains(box(tail)) ? "true" : "false";
            }
            if (tag.equals("ksrm")) {
                return m.keySet().remove(box(tail)) ? "true" : "false";
            }
            if (tag.equals("eshas") || tag.equals("esrm")) {
                int eq = tail.lastIndexOf('=');
                Map.Entry<Object, Object> e = new java.util.AbstractMap.SimpleEntry<Object, Object>(
                        box(tail.substring(0, eq)), box(tail.substring(eq + 1)));
                boolean r = tag.equals("eshas") ? m.entrySet().contains(e)
                        : m.entrySet().remove(e);
                return r ? "true" : "false";
            }
            if (tag.equals("nks")) {
                return m.navigableKeySet().toString();
            }
            if (tag.equals("nkshead") || tag.equals("nkstail")) {
                int c = tail.lastIndexOf(',');
                Object k = box(c < 0 ? tail : tail.substring(0, c));
                boolean inc = c < 0 || tail.substring(c + 1).equals("true");
                return tag.equals("nkshead")
                        ? m.navigableKeySet().headSet(k, inc).toString()
                        : m.navigableKeySet().tailSet(k, inc).toString();
            }
            if (tag.equals("nksfirst")) {
                return say(m.navigableKeySet().first());
            }
            if (tag.equals("nkslast")) {
                return say(m.navigableKeySet().last());
            }
            if (tag.equals("nkslower")) {
                return say(m.navigableKeySet().lower(box(tail)));
            }
            if (tag.equals("nksfloor")) {
                return say(m.navigableKeySet().floor(box(tail)));
            }
            if (tag.equals("nksceiling")) {
                return say(m.navigableKeySet().ceiling(box(tail)));
            }
            if (tag.equals("nkshigher")) {
                return say(m.navigableKeySet().higher(box(tail)));
            }
            if (tag.equals("nkspfirst")) {
                return say(m.navigableKeySet().pollFirst());
            }
            if (tag.equals("nksplast")) {
                return say(m.navigableKeySet().pollLast());
            }
            if (tag.equals("nksdit")) {
                StringBuilder b = new StringBuilder();
                Iterator<Object> it = m.navigableKeySet().descendingIterator();
                while (it.hasNext()) {
                    if (b.length() > 0) {
                        b.append(',');
                    }
                    b.append(say(it.next()));
                }
                return b.toString();
            }
            if (tag.equals("nksdesc")) {
                return m.navigableKeySet().descendingSet().toString();
            }
            if (tag.equals("nkstoa")) {
                return java.util.Arrays.toString(m.navigableKeySet().toArray());
            }
            if (tag.equals("nkscmp")) {
                return say(m.navigableKeySet().comparator());
            }
            if (tag.equals("kshash")) {
                return Integer.toString(m.keySet().hashCode());
            }
            if (tag.equals("eshar")) {
                return Integer.toString(m.entrySet().hashCode());
            }
            if (tag.equals("nkssub")) {
                String[] p = tail.split(",");
                if (p.length == 2) {
                    return m.navigableKeySet().subSet(box(p[0]), true,
                            box(p[1]), false).toString();
                }
                return m.navigableKeySet().subSet(box(p[0]), p[1].equals("true"),
                        box(p[2]), p[3].equals("true")).toString();
            }
        } catch (RuntimeException e) {
            return "!" + e.getClass().getSimpleName();
        } catch (Error e) {
            return "!" + e.getClass().getSimpleName();
        }
        return "!UnknownAsk";
    }

    static List<String[]> rows = new ArrayList<String[]>();

    static void ask(String spec, String... asks) {
        for (String one : asks) {
            rows.add(new String[] {spec, one});
        }
    }

    /** The asks of an array, and then a few more of their own. */
    static void askWith(String spec, String[] asks, String... extra) {
        ask(spec, asks);
        ask(spec, extra);
    }

    /** The nine pairs 1..9 with the values 101..109. */
    static final String NINE = "col:1,2,3,4,5,6,7,8,9";

    public static void main(String[] args) {
        String[] asksOfAWindow = {
            "vstr", "vsize", "vempty", "vhash", "vks", "vallv", "ves", "vesit",
            "vdks", "vfe", "vle", "vfk", "vlk", "veqself",
        };
        String[] asksAround = {
            "vget:1", "vget:3", "vget:4", "vget:6", "vget:8", "vget:9", "vget:0",
            "vhas:3", "vhas:8", "vhas:9",
            "vhasv:101", "vhasv:104", "vhasv:108", "vhasv:109",
            "vce:2", "vce:3", "vce:6", "vce:7", "vce:8", "vce:9",
            "vfl:2", "vfl:3", "vfl:6", "vfl:7", "vfl:8", "vfl:9",
            "vhe:2", "vhe:3", "vhe:6", "vhe:7", "vhe:8", "vhe:9",
            "vlo:2", "vlo:3", "vlo:6", "vlo:7", "vlo:8", "vlo:9",
            "vck:2", "vck:8", "vck:9", "vflk:2", "vflk:9",
            "vhk:2", "vhk:8", "vhk:9", "vlok:2", "vlok:9",
        };

        String[] asksAsCollection = {
            "vkshas:3", "vkshas:5", "vkshas:9", "vksrm:3", "vksrm:5", "vksrm:9",
            "allhas:103", "allhas:105", "allhas:109", "allrm:103", "allrm:105", "allrm:109",
            "veshas:3=103", "veshas:5=105", "veshas:5=999", "veshas:9=109",
            "vesrm:3=103", "vesrm:5=105", "vesrm:5=999", "vesrm:9=109",
            "vnks", "vnkshead:5", "vnkshead:9", "vnkssub:4,8", "vnkssub:2,3",
        };

        String in = NINE + ";mk:sm:3,8";

        String[] asksOfTheKeySet = {
            "vnksfirst", "vnkslast", "vnkspfirst", "vnksplast", "vnksdit", "vnksdesc",
            "vnkstoa", "vkshash", "veshar",
            "vnkslower:3", "vnkslower:5", "vnkslower:9",
            "vnksfloor:3", "vnksfloor:5", "vnksfloor:9",
            "vnksceiling:3", "vnksceiling:5", "vnksceiling:9",
            "vnkshigher:3", "vnkshigher:5", "vnkshigher:9",
        };

        // 0a. Removing a value through a window reaches only the pairs the
        //     window holds; removing a key that is nothing is refused.
        ask(in, "vkshas:~", "vksrm:~");
        ask("col:1,2,3", "kshas:~", "ksrm:~");
        ask(in + ";do:vrm:101", "str", "vstr", "size", "vsize");
        ask(in + ";do:vrm:109", "str", "vstr", "size", "vsize");
        ask(in + ";do:vrm:104", "str", "vstr", "size", "vsize");
        ask(in + ";do:vrm:999", "str", "vstr", "size", "vsize");
        ask(in + ";mkv:hm:6;do:vrm:106", "str", "vstr", "size", "vsize");
        ask(in + ";mkv:hm:6;do:vrm:101", "str", "vstr", "size", "vsize");
        ask(in + ";mkv:hm:6;do:vrm:104", "str", "vstr", "size", "vsize");

        // 0. The key set of a window, cut at the window's own ends: the
        //    Android sources allow the end itself when both sides leave it
        //    out, and nothing beyond it.
        ask(NINE + ";mk:sm:3,false,8,false", "vnkshead:8", "vnkshead:8,false", "vnkshead:8,true",
                "vnkstail:3,false", "vnkstail:3,true", "vnkssub:3,false,8,false",
                "vnkssub:3,true,8,false", "vnks", "vstr", "vsize");
        ask(NINE + ";mk:sm:3,false,8,false", "vnkshead:8", "vnks", "vstr", "vsize");
        ask(NINE + ";mk:sm:3,false,8,true", "vnkshead:9", "vnks", "vstr");
        ask(NINE + ";mk:sm:3,true,8,false", "vnkshead:8", "vnkstail:8", "vnks");
        ask(NINE + ";mk:sm:3,false,8,false", "vnkstail:3", "vnkstail:2", "vnks");
        ask(NINE + ";mk:sm:3,true,8,true", "vnkshead:8", "vnkstail:3", "vnks");
        ask(NINE + ";mk:sm:3,false,8,true;mkv:dm", "vnkssub:8,4", "vnkssub:4,8", "vnkshead:8");
        ask(NINE + ";mk:sm:3,false,8,false;mkv:hm:6", "vnkshead:6", "vnkssub:4,6", "vnks");

        // 1. A window and the windows inside it, in all four spellings.
        ask(in, asksOfAWindow);
        ask(in, asksAround);
        ask(in + ";mkv:hm:6", asksOfAWindow);
        ask(in + ";mkv:hm:6", asksAround);
        ask(in + ";mkv:tm:5", asksOfAWindow);
        ask(in + ";mkv:tm:5", asksAround);
        ask(in + ";mkv:sm:4,7", asksOfAWindow);
        ask(in + ";mkv:sm:4,7", asksAround);
        ask(in + ";mkv:hm:6;mkv:tm:4", asksOfAWindow);
        ask(in + ";mkv:hm:6;mkv:tm:4", asksAround);

        // 2. Inclusive and exclusive ends, asked of a window of a window.
        ask(in + ";mkv:hm:6,true", asksOfAWindow);
        ask(in + ";mkv:hm:6,false", asksOfAWindow);
        ask(in + ";mkv:tm:4,true", asksOfAWindow);
        ask(in + ";mkv:tm:4,false", asksOfAWindow);
        ask(in + ";mkv:sm:4,true,7,true", asksOfAWindow);
        ask(in + ";mkv:sm:4,false,7,false", asksOfAWindow);
        ask(in + ";mk:sm:3,false,8,true;mkv:hm:8,true", asksOfAWindow);
        ask(in + ";mk:sm:3,false,8,true;mkv:hm:8,false", asksOfAWindow);

        // 3. A window cut past the ends of the window it is cut from: legal
        //    and clamped, or refused when an end lies outside the range.
        ask(in + ";mkv:hm:2", asksOfAWindow);
        ask(in + ";mkv:hm:9", asksOfAWindow);
        ask(in + ";mkv:tm:2", asksOfAWindow);
        ask(in + ";mkv:tm:9", asksOfAWindow);
        ask(in + ";mkv:hm:3", asksOfAWindow);
        ask(in + ";mkv:tm:8", asksOfAWindow);
        ask(in + ";mkv:sm:1,5", asksOfAWindow);
        ask(in + ";mkv:sm:3,9", asksOfAWindow);
        ask(in + ";mkv:sm:8,3", asksOfAWindow);
        ask(in + ";mkv:sm:2,4", asksOfAWindow);
        ask(in + ";mkv:sm:7,9", asksOfAWindow);
        ask(in + ";mkv:sm:3,8", asksOfAWindow);
        // an end equal to the window's own end, both ways round
        ask(in + ";mkv:sm:3,true,8,false", asksOfAWindow);
        ask(in + ";mkv:sm:3,false,8,true", asksOfAWindow);

        // 4. A window of the map walked down, and windows of that.
        String down = NINE + ";mk:dm";
        ask(down, asksOfAWindow);
        ask(down, asksAround);
        ask(down + ";mkv:hm:7", asksOfAWindow);
        ask(down + ";mkv:tm:7", asksOfAWindow);
        ask(down + ";mkv:hm:7,true", asksOfAWindow);
        ask(down + ";mkv:tm:7,true", asksOfAWindow);
        ask(down + ";mkv:sm:7,3", asksOfAWindow);
        ask(down + ";mkv:sm:3,7", asksOfAWindow);
        ask(down + ";mkv:dm", asksOfAWindow);
        ask(down + ";mkv:dm", asksAround);
        ask(down + ";mkv:dm;mkv:hm:5", asksOfAWindow);

        // 5. A window of a window of a map walked down.
        String downIn = NINE + ";mk:sm:3,8;mkv:dm";
        ask(downIn, asksOfAWindow);
        ask(downIn, asksAround);
        ask(downIn + ";mkv:hm:6", asksOfAWindow);
        ask(downIn + ";mkv:tm:6", asksOfAWindow);
        ask(downIn + ";mkv:sm:6,4", asksOfAWindow);
        ask(downIn + ";mkv:dm", asksOfAWindow);
        ask(downIn + ";mkv:dm;mkv:hm:6", asksOfAWindow);

        // 6. The two other spellings of a window, then a window of them.
        String tail = NINE + ";mk:tm:5";
        ask(tail, asksOfAWindow);
        ask(tail + ";mkv:hm:8", asksOfAWindow);
        ask(tail + ";mkv:hm:5", asksOfAWindow);
        ask(tail + ";mkv:sm:6,9", asksOfAWindow);
        String head = NINE + ";mk:hm:5";
        ask(head, asksOfAWindow);
        ask(head + ";mkv:tm:2", asksOfAWindow);
        ask(head + ";mkv:tm:5", asksOfAWindow);
        ask(head + ";mkv:sm:1,3", asksOfAWindow);

        // 7. Windows of amap that holds one pair, and of an empty map.
        String one = "col:5;mk:sm:3,8";
        ask(one, asksOfAWindow);
        ask(one + ";mkv:hm:4", asksOfAWindow);
        ask(one + ";mkv:hm:6", asksOfAWindow);
        ask(one + ";mkv:tm:6", asksOfAWindow);
        ask(one + ";mkv:sm:1,5", asksOfAWindow);
        ask(one + ";mkv:sm:3,8", asksOfAWindow);
        String empty = "new;mk:sm:3,8";
        ask(empty, asksOfAWindow);
        ask(empty + ";mkv:hm:6", asksOfAWindow);
        ask(empty + ";mkv:sm:4,7", asksOfAWindow);
        ask(empty + ";mkv:dm", asksOfAWindow);

        // 8. What is done through a window of a window reaches the map, and
        //    only within the range the nested window keeps.
        String nested = in + ";mkv:hm:6";
        ask(nested + ";do:p:4", "vstr", "vsize", "str", "get:4", "size");
        ask(nested + ";do:p:7", "vstr", "vsize", "str", "get:7", "size");
        ask(nested + ";do:pv:4=404", "vstr", "get:4");
        ask(nested + ";do:rm:4", "vstr", "vsize", "str", "has:4", "size");
        ask(nested + ";do:rm:7", "vstr", "vsize", "str", "has:7", "size");
        ask(nested + ";do:pfe", "vstr", "vsize", "str", "size");
        ask(nested + ";do:ple", "vstr", "vsize", "str", "size");
        ask(nested + ";do:pal:2,4,5", "vstr", "vsize", "str", "size");
        ask(nested + ";do:cl", "vstr", "vsize", "str", "size");
        // the key set of a window walked, searched and cut.  The comparator
        // of the key set of a map that was walked down is a ReverseComparator
        // object, whose toString carries an identity hash, so that question is
        // only put where the answer is the same every run (null, meaning the
        // keys keep their own order).
        askWith(in, asksOfTheKeySet, "vnkscmp");
        askWith(in + ";mkv:hm:6", asksOfTheKeySet, "vnkscmp");
        ask(in + ";mkv:dm", asksOfTheKeySet);
        ask(down, asksOfTheKeySet);
        askWith(empty, asksOfTheKeySet, "vnkscmp");
        askWith(NINE + ";mk:sm:3,false,8,false", asksOfTheKeySet, "vnkscmp");
        // the views of a window read as collections, and taken out of it
        ask(nested, asksAsCollection);
        ask(in + ";mkv:tm:6", asksAsCollection);
        ask(in + ";mkv:dm", asksAsCollection);
        ask(in + ";mkv:hm:6", asksAsCollection);
        // a pair whose value is nothing, put through the map
        ask(in + ";pv:4=~;mkv:hm:6", "veshas:4=~", "vesrm:4=~", "allhas:104", "allrm:104",
                "vstr", "vsize", "str");
        ask(in + ";pv:4=~;mkv:hm:6;do:pv:4=104", "veshas:4=~", "vstr", "get:4");

        ask(nested + ";do:p:~", "vstr");
        ask(nested + ";do:rm:~", "vstr");

        // 9. A window of a window keeps looking at the map it was cut from.
        ask(nested + ";p:4;p:7;p:12", "vstr", "vks", "vsize");
        ask(in + ";mkv:tm:6;p:5;p:9", "vstr", "vks", "vsize");
        ask(in + ";mkv:tm:6;rm:5;rm:9", "vstr", "vks", "vsize");

        // The hash of a set of keys wraps at 32 bits, as java's does.
        ask("col:2000000000=1,1000000000=2", "kshash", "eshar", "size");
        ask("col:2000000000=1,1000000000=2;mk:sm:0,2000000000", "kshash", "eshar", "vsize");

        StringBuilder out = new StringBuilder();
        for (String[] row : rows) {
            String trouble = walk(row[0]);
            String got = trouble.length() > 0 ? trouble : answer(row[1]);
            out.append('Q').append(SEP).append(row[0]).append(SEP)
                    .append(row[1]).append(SEP).append(got).append('\n');
        }
        System.out.print(out);
    }
}
