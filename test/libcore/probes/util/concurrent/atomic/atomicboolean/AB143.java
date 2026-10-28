/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

import java.util.concurrent.atomic.AtomicBoolean;

/**
 * What java.util.concurrent.atomic.AtomicBoolean answers, one line per run.
 *
 * A run is written <code>start;step;step;...</code>: start is 1 or 0, the value
 * the box is made with, and a step is one of
 *
 * <pre>
 *   g      get()                        answers 1 or 0
 *   c:A,B  compareAndSet(A, B)          answers 1 or 0
 *   w:A,B  weakCompareAndSet(A, B)      answers 1 or 0
 *   q:A    getAndSet(A)                 answers 1 or 0
 *   s:A    set(A)                       answers -
 *   l:A    lazySet(A)                   answers -
 * </pre>
 *
 * The output line is the start, the answers of the steps in order, and a final
 * get(), separated by tabs.
 */
public class AB143 {

    static final String[] RUNS = {
        "0;g;q:1;g",
        "1;g;q:0;g",
        "0;c:0,1;g",
        "0;c:1,0;g",
        "1;c:1,0;g",
        "1;c:0,1;g",
        "0;w:0,1;g",
        "0;w:1,0;g",
        "1;w:1,0;g",
        "1;w:0,1;g",
        "0;s:1;g;s:0;g",
        "0;l:1;g;l:0;g",
        "0;c:0,1;c:1,0;c:0,1;g",
        "1;q:0;q:1;q:0;g",
        "0;q:1;c:1,0;c:0,1;g",
        "0;s:1;w:1,0;g",
        "0;s:1;c:0,0;g",
        "1;l:0;c:0,1;g",
        "0;g;g;g;g",
        "1;q:1;q:1;q:1;g",
        "0;s:1;c:1,0;s:0;c:0,0;g",
        "1;w:1,0;w:0,1;w:0,1;g",
    };

    static String answer(boolean b) {
        return b ? "1" : "0";
    }

    public static void main(String[] args) {
        for (String run : RUNS) {
            String[] steps = run.split(";");
            AtomicBoolean box = new AtomicBoolean("1".equals(steps[0]));
            StringBuilder out = new StringBuilder(steps[0]);
            for (int i = 1;  i < steps.length;  i++) {
                String step = steps[i];
                char op = step.charAt(0);
                String rest = step.substring(1);
                switch (op) {
                    case 'g':
                        out.append('\t').append(answer(box.get()));
                        break;
                    case 'q':
                        out.append('\t').append(answer(box.getAndSet(value(rest))));
                        break;
                    case 's':
                        box.set(value(rest));
                        out.append('\t').append('-');
                        break;
                    case 'l':
                        box.lazySet(value(rest));
                        out.append('\t').append('-');
                        break;
                    case 'c':
                        out.append('\t').append(answer(box.compareAndSet(
                                value(rest.substring(0, rest.indexOf(','))),
                                value(rest.substring(rest.indexOf(',') + 1)))));
                        break;
                    case 'w':
                        out.append('\t').append(answer(box.weakCompareAndSet(
                                value(rest.substring(0, rest.indexOf(','))),
                                value(rest.substring(rest.indexOf(',') + 1)))));
                        break;
                    default:
                        throw new IllegalArgumentException(step);
                }
            }
            out.append('\t').append(answer(box.get()));
            System.out.println(run + "\t" + out);
        }
    }

    /** ":1" is true, ":0" is false. */
    static boolean value(String text) {
        if (text.startsWith(":")) {
            text = text.substring(1);
        }
        if (text.equals("1")) {
            return true;
        }
        if (text.equals("0")) {
            return false;
        }
        throw new IllegalArgumentException(text);
    }
}
