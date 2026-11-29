public class Prog {
    static String present(Object s) {
        return !s.equals("") ? "yes " + s : "no";
    }

    static Object firstNonEmpty(Object a, Object b) {
        if (!a.equals("")) {
            return a;
        }
        return b;
    }

    public static void run() {
        System.out.println(present(""));
        System.out.println(present("a"));
        System.out.println(firstNonEmpty("", "fallback"));
        System.out.println(firstNonEmpty("first", "fallback"));
        Object s = "";
        while (s.equals("")) {
            s = s + "filled";
        }
        System.out.println(s);
    }
}
